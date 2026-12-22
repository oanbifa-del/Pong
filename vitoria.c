#include "vitoria.h"
#include "config.h"

#include <SDL2/SDL_ttf.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define AUDIO_RATE 44100
#define AUDIO_CHANNELS 2
#define TAMANHO_BUFFER_QUADROS 90      // pipeline de 3 quadros
#define LIMITE_RESSINCRONIZACAO_MS 250 // limiar generoso: só corrige engasgos reais

static AVCodecContext *codecAudio = NULL;
static SwrContext *conversorAudio = NULL;
static SDL_AudioDeviceID dispositivoAudio = 0;

typedef struct {
    AVFrame *frame;
    int64_t pts;
    bool pronto;
} SlotQuadro;

static SlotQuadro bufferQuadros[TAMANHO_BUFFER_QUADROS];
static int headBuffer = 0;     // próximo slot a consumir
static int countBuffer = 0;    // quantos prontos no anel

static int indiceVideo = -1;
static int indiceAudio = -1;
static int64_t ptsInicial = AV_NOPTS_VALUE;   // PTS absoluto do primeiro quadro
static bool audioAberto = false;
static SDL_Texture *textoContinuar = NULL;
static SDL_Rect destinoMensagem;

// --- Referências de tempo para o novo pacing (resetadas em iniciarVitoria) ---
static Uint32 g_baseMs = 0;              // instante (relógio do sistema) da âncora atual

static void liberarAudio(void)
{
    if (dispositivoAudio)
    {
        SDL_ClearQueuedAudio(dispositivoAudio);
        SDL_CloseAudioDevice(dispositivoAudio);
        dispositivoAudio = 0;
    }

    if (conversorAudio)
        swr_free(&conversorAudio);

    if (codecAudio)
        avcodec_free_context(&codecAudio);

    audioAberto = false;
}

static void liberarMensagem(void)
{
    if (textoContinuar)
    {
        SDL_DestroyTexture(textoContinuar);
        textoContinuar = NULL;
    }
}

static bool iniciarAudio(AVFormatContext *formato)
{
    if (indiceAudio < 0)
        return true;

    AVStream *stream = formato->streams[indiceAudio];
    const AVCodec *decoder =
        avcodec_find_decoder(stream->codecpar->codec_id);

    if (!decoder)
        return false;

    codecAudio = avcodec_alloc_context3(decoder);

    if (!codecAudio)
        return false;

    if (avcodec_parameters_to_context(codecAudio,
                                      stream->codecpar) < 0)
        return false;

    if (avcodec_open2(codecAudio, decoder, NULL) < 0)
        return false;

    AVChannelLayout layoutSaida = AV_CHANNEL_LAYOUT_STEREO;

    if (codecAudio->ch_layout.nb_channels == 0)
        return false;

    int resultado = swr_alloc_set_opts2(
        &conversorAudio,
        &layoutSaida,
        AV_SAMPLE_FMT_S16,
        AUDIO_RATE,
        &codecAudio->ch_layout,
        codecAudio->sample_fmt,
        codecAudio->sample_rate,
        0,
        NULL);

    if (resultado < 0 ||
        !conversorAudio ||
        swr_init(conversorAudio) < 0)
        return false;

    SDL_AudioSpec desejado = {0};
    SDL_AudioSpec obtido = {0};

    desejado.freq = AUDIO_RATE;
    desejado.format = AUDIO_S16SYS;
    desejado.channels = AUDIO_CHANNELS;
    desejado.samples = 2048;

    dispositivoAudio = SDL_OpenAudioDevice(
        NULL, 0, &desejado, &obtido, 0);

    if (!dispositivoAudio)
        return false;

    audioAberto = true;
    return true;
}

static void processarAudio(AVPacket *pacote)
{
    if (!audioAberto)
        return;

    if (avcodec_send_packet(codecAudio, pacote) < 0)
        return;

    AVFrame *frame = av_frame_alloc();

    if (!frame)
        return;

    while (avcodec_receive_frame(codecAudio, frame) == 0)
    {
        int amostras = av_rescale_rnd(
            swr_get_delay(conversorAudio,
                          codecAudio->sample_rate) +
            frame->nb_samples,
            AUDIO_RATE,
            codecAudio->sample_rate,
            AV_ROUND_UP);

        uint8_t *saida = NULL;
        int tamanho = 0;

        if (av_samples_alloc(&saida, &tamanho,
                             AUDIO_CHANNELS, amostras,
                             AV_SAMPLE_FMT_S16, 0) < 0)
            break;

        int quantidade = swr_convert(
            conversorAudio,
            &saida,
            amostras,
            (const uint8_t **)frame->extended_data,
            frame->nb_samples);

        if (quantidade > 0)
        {
            SDL_QueueAudio(
                dispositivoAudio,
                saida,
                quantidade * AUDIO_CHANNELS * sizeof(int16_t));
        }

        av_freep(&saida);
        av_frame_unref(frame);
    }

    av_frame_free(&frame);
}

static bool prepararMensagem(SDL_Renderer *renderer)
{
    TTF_Font *fonte = TTF_OpenFont(
        "assets/fonts/Orbitron-Bold.ttf", 50);

    if (!fonte)
    {
        printf("Erro ao carregar fonte: %s\n", TTF_GetError());
        return false;
    }

    SDL_Color cinza = {180, 180, 180, 255};

    SDL_Surface *superficie = TTF_RenderUTF8_Blended(
        fonte,
        "Pressione Qualquer Tecla Para Continuar...",
        cinza);

    TTF_CloseFont(fonte);

    if (!superficie)
        return false;

    textoContinuar = SDL_CreateTextureFromSurface(
        renderer, superficie);

    destinoMensagem = (SDL_Rect){
        (SCREEN_WIDTH - superficie->w) / 2,
        SCREEN_HEIGHT - 180,
        superficie->w,
        superficie->h
    };

    SDL_FreeSurface(superficie);

    return textoContinuar != NULL;
}

// Converte um delta de PTS (em unidades de time_base) para milissegundos.
static double ptsParaMs(int64_t deltaPts, AVRational timeBase)
{
    return (double)deltaPts * av_q2d(timeBase) * 1000.0;
}

static int threadDecodificacao(void *dados)
{
    TelaVitoria *vitoria = (TelaVitoria *)dados;
    AVFormatContext *formato = vitoria->formato;
    AVCodecContext *codec = vitoria->codec;

    AVPacket *pacoteThread = av_packet_alloc();
    AVFrame *frameThread = av_frame_alloc();
    if (!pacoteThread || !frameThread) {
        av_packet_free(&pacoteThread);
        av_frame_free(&frameThread);
        return -1;
    }

    while (!SDL_AtomicGet(&vitoria->encerrarThread)) {
        int ret = av_read_frame(formato, pacoteThread);
        if (ret < 0) {
            SDL_LockMutex(vitoria->mutex);
            vitoria->fimVideo = true;
            SDL_CondSignal(vitoria->condicao);
            SDL_UnlockMutex(vitoria->mutex);
            break;
        }

        if (pacoteThread->stream_index == indiceVideo) {
            if (avcodec_send_packet(codec, pacoteThread) >= 0) {
                while (avcodec_receive_frame(codec, frameThread) >= 0) {
                    SDL_LockMutex(vitoria->mutex);

                    while (countBuffer >= TAMANHO_BUFFER_QUADROS &&
                           !SDL_AtomicGet(&vitoria->encerrarThread)) {
                        SDL_CondWait(vitoria->condicao, vitoria->mutex);
                    }

                    if (!SDL_AtomicGet(&vitoria->encerrarThread)) {
                        int slot = (headBuffer + countBuffer) % TAMANHO_BUFFER_QUADROS;
                        av_frame_unref(bufferQuadros[slot].frame);
                        av_frame_ref(bufferQuadros[slot].frame, frameThread);
                        bufferQuadros[slot].pts =
                            frameThread->best_effort_timestamp;
                        bufferQuadros[slot].pronto = true;
                        countBuffer++;
                        SDL_CondSignal(vitoria->condicao);
                    }

                    SDL_UnlockMutex(vitoria->mutex);
                    av_frame_unref(frameThread);
                }
            }
        }
        else if (pacoteThread->stream_index == indiceAudio) {
            processarAudio(pacoteThread);
        }

        av_packet_unref(pacoteThread);
    }

    av_packet_free(&pacoteThread);
    av_frame_free(&frameThread);
    return 0;
}

bool iniciarVitoria(TelaVitoria *vitoria,
                    SDL_Renderer *renderer,
                    int vencedor)
{
    const char *arquivo = vencedor == 1
        ? "assets/images/vitoria_azul.mp4"
        : "assets/images/vitoria_vermelho.mp4";

    avformat_network_init();

    AVFormatContext *formato = NULL;

    if (avformat_open_input(&formato, arquivo,
                            NULL, NULL) < 0)
    {
        printf("Erro ao abrir vídeo: %s\n", arquivo);
        return false;
    }

    if (avformat_find_stream_info(formato, NULL) < 0)
    {
        avformat_close_input(&formato);
        return false;
    }

    indiceVideo = -1;
    indiceAudio = -1;

    for (unsigned int i = 0; i < formato->nb_streams; i++)
    {
        if (formato->streams[i]->codecpar->codec_type ==
            AVMEDIA_TYPE_VIDEO && indiceVideo < 0)
            indiceVideo = i;

        if (formato->streams[i]->codecpar->codec_type ==
            AVMEDIA_TYPE_AUDIO && indiceAudio < 0)
            indiceAudio = i;
    }

    if (indiceVideo < 0)
    {
        avformat_close_input(&formato);
        return false;
    }

    AVCodecParameters *parametros =
        formato->streams[indiceVideo]->codecpar;

    const AVCodec *decoder =
        avcodec_find_decoder(parametros->codec_id);

    if (!decoder)
    {
        avformat_close_input(&formato);
        return false;
    }

    AVCodecContext *codec = avcodec_alloc_context3(decoder);

    if (codec)
        codec->thread_count = 0; // 0 = automático

    if (!codec ||
        avcodec_parameters_to_context(codec, parametros) < 0 ||
        avcodec_open2(codec, decoder, NULL) < 0)
    {
        if (codec)
            avcodec_free_context(&codec);

        avformat_close_input(&formato);
        return false;
    }

    AVFrame *frame = av_frame_alloc();
    AVFrame *frameRGB = av_frame_alloc();

    if (!frame || !frameRGB)
    {
        av_frame_free(&frame);
        av_frame_free(&frameRGB);
        avcodec_free_context(&codec);
        avformat_close_input(&formato);
        return false;
    }

    int largura = codec->width;
    int altura = codec->height;

    uint8_t *buffer = av_malloc(
        av_image_get_buffer_size(
            AV_PIX_FMT_RGB24, largura, altura, 1));

    if (!buffer)
    {
        av_frame_free(&frame);
        av_frame_free(&frameRGB);
        avcodec_free_context(&codec);
        avformat_close_input(&formato);
        return false;
    }

    av_image_fill_arrays(
        frameRGB->data,
        frameRGB->linesize,
        buffer,
        AV_PIX_FMT_RGB24,
        largura,
        altura,
        1);

    struct SwsContext *escala = sws_getContext(
        largura, altura, codec->pix_fmt,
        largura, altura, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, NULL, NULL, NULL);

    SDL_Texture *textura = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_IYUV,
        SDL_TEXTUREACCESS_STREAMING,
        largura,
        altura);

    if (!escala || !textura)
    {
        if (escala)
            sws_freeContext(escala);

        if (textura)
            SDL_DestroyTexture(textura);

        av_free(buffer);
        av_frame_free(&frame);
        av_frame_free(&frameRGB);
        avcodec_free_context(&codec);
        avformat_close_input(&formato);
        return false;
    }

    vitoria->formato = formato;
    vitoria->codec = codec;
    vitoria->frame = frame;
    vitoria->frameRGB = frameRGB;
    vitoria->buffer = buffer;
    vitoria->escala = escala;
    vitoria->textura = textura;

    vitoria->largura = largura;
    vitoria->altura = altura;
    vitoria->vencedor = vencedor;
    vitoria->tempoInicio = SDL_GetTicks();
    vitoria->ativo = true;
    vitoria->mensagemVisivel = false;

    ptsInicial = AV_NOPTS_VALUE;

    vitoria->mutex = SDL_CreateMutex();
    vitoria->condicao = SDL_CreateCond();

    for (int i = 0; i < TAMANHO_BUFFER_QUADROS; i++) {
        bufferQuadros[i].frame = av_frame_alloc();
        bufferQuadros[i].pts = AV_NOPTS_VALUE;
        bufferQuadros[i].pronto = false;
    }
    headBuffer = 0;
    countBuffer = 0;

    // Reset das referências de tempo do novo pacing.
    g_baseMs = 0;

    vitoria->fimVideo = false;
    SDL_AtomicSet(&vitoria->encerrarThread, 0);
    vitoria->threadVideo = NULL;

    if (!vitoria->mutex || !vitoria->condicao)
    {
        encerrarVitoria(vitoria);
        return false;
    }

    if (!prepararMensagem(renderer) ||
        !iniciarAudio(formato))
    {
        encerrarVitoria(vitoria);
        return false;
    }

    if (dispositivoAudio)
        SDL_PauseAudioDevice(dispositivoAudio, 0);

    // Inicia a decodificação do vídeo em segundo plano.
    vitoria->threadVideo = SDL_CreateThread(
        threadDecodificacao,
        "ThreadVideo",
        vitoria);

    if (!vitoria->threadVideo)
    {
        printf("Erro ao criar thread: %s\n", SDL_GetError());
        encerrarVitoria(vitoria);
        return false;
    }

    return true;
}

bool atualizarVitoria(TelaVitoria *vitoria, SDL_Renderer *renderer)
{
    if (!vitoria->ativo)
        return false;

    Uint32 tempoAgora = SDL_GetTicks();

    SDL_LockMutex(vitoria->mutex);

    static Uint32 ultimoLog = 0;
    if (tempoAgora - ultimoLog >= 500) {
        printf("t=%u ms, buffer=%d\n",
               (unsigned)(tempoAgora - vitoria->tempoInicio), countBuffer);
        ultimoLog = tempoAgora;
    }

    if (countBuffer > 0) {
        int slot = headBuffer;
        AVStream *stream =
            ((AVFormatContext *)vitoria->formato)->streams[indiceVideo];

        int64_t pts = bufferQuadros[slot].pts;
        if (pts == AV_NOPTS_VALUE) pts = 0;

        // Primeira exibição deste trecho (ou após uma reancoragem):
        // este quadro passa a valer "agora".
        if (ptsInicial == AV_NOPTS_VALUE) {
            ptsInicial = pts;
            g_baseMs   = tempoAgora;
        }

        // Tempo deste quadro relativo à âncora atual, em milissegundos.
        double relMs = ptsParaMs(pts - ptsInicial, stream->time_base);

        // Quanto já passou em relação ao momento planejado desta
        // exibição (positivo = atrasado; negativo = adiantado).
        double desvioMs = (double)(tempoAgora - g_baseMs) - relMs;

        // Reancora apenas em desvios GRANDES (engasgos reais, nunca
        // pelo jitter normal de apresentação).
        if (desvioMs < -(double)LIMITE_RESSINCRONIZACAO_MS ||
            desvioMs >  (double)LIMITE_RESSINCRONIZACAO_MS) {
            g_baseMs = tempoAgora - (Uint32)relMs;
            desvioMs = 0.0;
        }

        // Descarta quadros atrasados (só se o próximo já deveria estar na tela)
        while (countBuffer > 1) {
            int prox = (headBuffer + 1) % TAMANHO_BUFFER_QUADROS;
            double proxMs = ptsParaMs(bufferQuadros[prox].pts - ptsInicial,
                                      stream->time_base);
            if ((double)(tempoAgora - g_baseMs) < proxMs)
                break;

            av_frame_unref(bufferQuadros[headBuffer].frame);
            bufferQuadros[headBuffer].pronto = false;
            headBuffer = slot = prox;
            countBuffer--;
            SDL_CondSignal(vitoria->condicao);
        }

        if (desvioMs >= 0.0) {
            AVFrame *f = bufferQuadros[slot].frame;

            SDL_UpdateYUVTexture(
                vitoria->textura, NULL,
                f->data[0], f->linesize[0],   // Y
                f->data[1], f->linesize[1],   // U
                f->data[2], f->linesize[2]);  // V


            av_frame_unref(bufferQuadros[slot].frame);
            bufferQuadros[slot].pronto = false;
            headBuffer = (headBuffer + 1) % TAMANHO_BUFFER_QUADROS;
            countBuffer--;
            SDL_CondSignal(vitoria->condicao);
        }
    }

    bool terminou = vitoria->fimVideo && countBuffer == 0;

    SDL_UnlockMutex(vitoria->mutex);

    /* ---- render fora da mutex ---- */

    SDL_RenderClear(renderer);

    int largura, altura;
    SDL_GetRendererOutputSize(renderer, &largura, &altura);

    SDL_Rect destino = { 0, 0, largura, altura };
    SDL_RenderCopy(renderer, vitoria->textura, NULL, &destino);

    // Comportamento ORIGINAL do aviso: surge aos 6 s e pisca a cada 500 ms.
    Uint32 tempo = SDL_GetTicks() - vitoria->tempoInicio;

    if (tempo >= 6000 && (tempo / 500) % 2 == 0)
    {
        SDL_RenderCopy(renderer, textoContinuar, NULL, &destinoMensagem);
    }

    SDL_RenderPresent(renderer);

    if (terminou)
    {
        if (!dispositivoAudio ||
            SDL_GetQueuedAudioSize(dispositivoAudio) == 0)
            return false;   // devolve o controle ao jogo
    }

    return true;
}

void encerrarVitoria(TelaVitoria *vitoria)
{
    if (!vitoria)
        return;

    // Solicita o encerramento da thread.
    if (vitoria->threadVideo)
    {
        SDL_LockMutex(vitoria->mutex);
        SDL_AtomicSet(&vitoria->encerrarThread, 1);
        SDL_CondSignal(vitoria->condicao);
        SDL_UnlockMutex(vitoria->mutex);

        SDL_WaitThread(vitoria->threadVideo, NULL);
        vitoria->threadVideo = NULL;
    }

    liberarAudio();
    liberarMensagem();

    if (vitoria->textura)
        SDL_DestroyTexture(vitoria->textura);

    if (vitoria->escala)
        sws_freeContext(vitoria->escala);

    if (vitoria->buffer)
        av_free(vitoria->buffer);

    if (vitoria->frame)
        av_frame_free((AVFrame **)&vitoria->frame);

    if (vitoria->frameRGB)
        av_frame_free((AVFrame **)&vitoria->frameRGB);

    if (vitoria->codec)
        avcodec_free_context((AVCodecContext **)&vitoria->codec);

    if (vitoria->formato)
        avformat_close_input(
            (AVFormatContext **)&vitoria->formato);

    vitoria->textura = NULL;
    vitoria->escala = NULL;
    vitoria->buffer = NULL;
    vitoria->frame = NULL;
    vitoria->frameRGB = NULL;
    vitoria->codec = NULL;
    vitoria->formato = NULL;
    vitoria->ativo = false;

    // Libera os mecanismos de sincronização.
    if (vitoria->condicao)
    {
        SDL_DestroyCond(vitoria->condicao);
        vitoria->condicao = NULL;
    }

    if (vitoria->mutex)
    {
        SDL_DestroyMutex(vitoria->mutex);
        vitoria->mutex = NULL;
    }

    for (int i = 0; i < TAMANHO_BUFFER_QUADROS; i++) {
        if (bufferQuadros[i].frame)
            av_frame_free(&bufferQuadros[i].frame);
        bufferQuadros[i].frame = NULL;
        bufferQuadros[i].pronto = false;
    }

    indiceVideo = -1;
    indiceAudio = -1;
    ptsInicial = AV_NOPTS_VALUE;
    g_baseMs = 0;
}
