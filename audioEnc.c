#define _GNU_SOURCE
#include <stdio.h>
#include <libavdevice/avdevice.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>    
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>      // [新增] exit 需要
#include <signal.h>

static volatile sig_atomic_t running = 1;

static void signal_handle(int sig)
{
    running = 0;
    (void)sig; //强制把参数转为void,就是告诉编译器"我知道这个参数没用到，别报警告了"
}
int main()
{
   /*  signal(SIGINT,signal_handle);
    signal(SIGTERM,signal_handle); */
    struct sigaction sa;
    sa.sa_handler = signal_handle;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;              // 不设 SA_RESTART，SIGINT 和 SIGTERM 都不会自动重启系统调用
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);


    avdevice_register_all();
    AVFormatContext *formatContext =avformat_alloc_context();
    AVInputFormat *inputFormat = av_find_input_format("alsa");
    int ret = avformat_open_input(&formatContext,"default",inputFormat,NULL);
    if(ret!=0)
    {
        printf("输入设备打开失败\n");
        return ret;
    }

    AVCodecContext *codecContext = avcodec_alloc_context3(NULL);
    codecContext->sample_rate = 48000;                  //采样率
    codecContext->channels = 2;                         //声道数
    codecContext->channel_layout = AV_CH_LAYOUT_STEREO; //声道布局
    codecContext->frame_size = 1024;                    //每帧采样点个数
    codecContext->sample_fmt = AV_SAMPLE_FMT_S16;       //采样格式
    codecContext->bit_rate = 64000;                     //比特率

    AVCodec *encoder = avcodec_find_encoder_by_name("pcm_alaw");
    if(encoder == NULL){
        printf("编码器查找失败!!!\n");
        avformat_close_input(&formatContext);
        return -1;
    }
    if (avcodec_open2(codecContext, encoder, NULL) != 0) {  // [修改] 原来是==0成功才打印，现在改为!=0失败直接清理退出
        printf("打开编码器失败\n");                         // [修改] 原来失败无提示
        avformat_close_input(&formatContext);  // [新增] 失败时释放资源
        return -1;
    }
    printf("打开编码器成功\n");
    AVPacket *packet = av_packet_alloc();
    AVPacket *encPacket = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    frame->channel_layout = AV_CH_LAYOUT_STEREO;
    frame->nb_samples = 1024;
    frame->format = AV_SAMPLE_FMT_S16;
    av_frame_get_buffer(frame,0);
    int cnt = 0;

    int sockfd = socket(AF_INET,SOCK_STREAM,0);
    if(sockfd < 0)
    {
        printf("socket创建失败\n");
        goto cleanup_ffmpeg;  // [新增] 跳到FFmpeg资源清理
    }
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(6556);
    addr.sin_addr.s_addr = inet_addr("192.168.100.75");
    printf("连接前\n");
    if (connect(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        if (running)
            printf("连接失败\n");
        else
            printf("用户中断\n");
        goto cleanup_socket;
    }
    printf("连接成功\n");
    while(running)
    {
        //从麦克风读取数据
        ret = av_read_frame(formatContext, packet);
        if (ret != 0) {
            printf("读取音频帧失败\n");
            break;
        }
        int pkt_size = packet->size;
        memcpy(frame->data[0]+ cnt*pkt_size,packet->data,packet->size);
        cnt++;
        av_packet_unref(packet);  // [新增] 每次用完packet必须unref，否则内部缓冲区持续增长
        if(cnt*pkt_size < 4096)
            continue;

        cnt = 0;
        //送到编码器
        avcodec_send_frame(codecContext,frame);
        //从编码器中获取数据
        while(1)
        {
            if(avcodec_receive_packet(codecContext,encPacket))
                break;
            write(sockfd,encPacket->data,encPacket->size);
            printf("发送一帧数据成功\n");
            av_packet_unref(encPacket);  // [新增] 每次用完encPacket必须unref
        }
    }
cleanup_socket:
    close(sockfd);  // [新增] 关闭socket

cleanup_ffmpeg:
    av_packet_free(&encPacket);           // [新增] 释放编码输出包
    av_packet_free(&packet);              // [新增] 释放读取包
    av_frame_free(&frame);                // [新增] 释放帧
    avcodec_free_context(&codecContext);  // [新增] 释放编码器上下文
    avformat_close_input(&formatContext); // [新增] 关闭输入设备

    printf("已安全退出\n");  // [新增] 退出完成提示
    return 0;
}
