#include "common.h"
#include "video.h"
#include "audio.h"
#include "lxy_muxer.h"
#include "netserve.h"
#include "netcheck.h"
void avrtsp();
extern volatile int g_server_running;  // 声明全局变量
extern volatile int g_push_enabled;
void *server_thread(void *arg)
{
    printf("Starting audio server thread...\n");
    serve_set();  // 调用服务器函数（阻塞）
    return NULL;
}
void *avrtsp_thread(void *arg)
{
    printf("Starting avrtsp thread...\n");
    avrtsp();  // 调用avrtsp函数（阻塞）
    return NULL;
}
void sig_fun(int sig)
{
    printf("Main received signal %d\n", sig);
    g_server_running = 0; 
}
int main()
{
    signal(SIGTERM, sig_fun);
    signal(SIGINT, sig_fun);

    pthread_t tid;
    pthread_create(&tid,NULL,server_thread,NULL);
    pthread_detach(tid); 
    pthread_t push_tid;
    pthread_create(&push_tid, NULL, avrtsp_thread, NULL);
    pthread_detach(push_tid);
    int sdmonitortime = 0;
    while(g_server_running)
    {
        int ok = can_push_stream();
        if (ok && !g_push_enabled)
        {
            printf("[netcheck] network UP, enable push\n");
            g_push_enabled = 1;
        }
        else if (!ok && g_push_enabled)
        {
            printf("[netcheck] network DOWN, disable push\n");
            g_push_enabled = 0;
        }
        sleep(3);
        sdmonitortime+=3;
        if(sdmonitortime >= 60)
        {
            sdmonitortime = 0;
            int usage = get_sd_usage_percent();
            printf("[sd] usage: %d%%\n", usage);

            if (usage >= 50)
            {
                printf("[sd] usage >= 95%%, deleting old files...\n");
                delete_oldest_files(10);
            }
        }
    }
    return 0;
}
void avrtsp()
{
    RK_MPI_SYS_Init();
    SAMPLE_COMM_ISP_Init(0, RK_AIQ_WORKING_MODE_NORMAL, RK_FALSE, "/oem/etc/iqfiles/");
    SAMPLE_COMM_ISP_Run(0);
    SAMPLE_COMM_ISP_SetFrameRate(0, 30); 
    init_rtsp0();
    init_rtsp1();
    ai_set();
    vi_set();
    RGA0_set();
    RGA1_set();
    RGA2_set();
    vi_rga0_bind_register_cb();
    vi_rga1_bind_register_cb();
    vi_rga2_bind_register_cb();
    aenc0_set();
    aenc1_set();
    ai_aenc0_Bind();
    ai_aenc1_Bind();
    aenc_callcb();
    venc0_set(IMAGE_TYPE_RGB888,1920,1080);
    venc1_set(IMAGE_TYPE_RGB888,640,480);
    venc2_set(IMAGE_TYPE_RGB888,640,480);
    venc0_register_cb();
    venc1_register_cb();
    muxer_set();
}