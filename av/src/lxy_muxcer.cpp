#include "lxy_muxer.h"
int get_sd_usage_percent()
{
    FILE *fp = popen("df /mnt/sdcard | awk 'NR==2{print $5}'", "r");
    if(!fp) return 0;
    char buffer[16];
    fgets(buffer,sizeof(buffer),fp);
    pclose(fp);
    return atoi(buffer);
}
static time_t get_file_mtime(const char *path)
{
    struct stat st;
    if(::stat(path, &st) != 0)
    {
        return 0;
    }
    return st.st_mtim.tv_sec;
}
int delete_oldest_files(int count)
{
    DIR *dir = opendir("/mnt/sdcard");
    if (!dir) return 0;
      // 用数组存放文件路径和修改时间
    #define MAX_FILES 1000
    char files[MAX_FILES][256];
    time_t mtimes[MAX_FILES];
    int file_count = 0;
    
    struct dirent *ent;
    while((ent = readdir(dir)) != NULL && file_count <MAX_FILES)
    {
        char *ext = strrchr(ent->d_name,'.');
        if(!ext || strcmp(ext,".mp4") != 0)
        {
            continue;
        }
        snprintf(files[file_count],sizeof(files[0]),"/mnt/sdcard/%s",ent->d_name);
        mtimes[file_count] = get_file_mtime(files[file_count]);
        file_count++;
    }
    closedir(dir);

    for(int i=0;i<file_count-1;i++)
    {
        for(int j=0;j<file_count-1-i;j++)
        {
            if(mtimes[j] > mtimes[j + 1])
            {
                    // 交换时间
                time_t tmp_t = mtimes[j];
                mtimes[j] = mtimes[j + 1];
                mtimes[j + 1] = tmp_t;
                // 同步交换文件路径
                char tmp_s[256];
                strcpy(tmp_s, files[j]);
                strcpy(files[j], files[j + 1]);
                strcpy(files[j + 1], tmp_s);
            }
            
        }
    }
    int deleted = 0;
    for (int i = 0; i < count && i < file_count; i++)
    {
        if (remove(files[i]) == 0)
        {
            printf("[sd] deleted: %s\n", files[i]);
            deleted++;
        }
    }
    return deleted;
}

void muxer_set()
{
    MUXER_CHN_ATTR_S attr;
    attr.enType = MUXER_TYPE_FLV;//封装类型
    attr.enMode = MUXER_MODE_AUTOSPLIT;//封装格式-- 自动分割
    attr.stSplitAttr.enSplitType = MUXER_SPLIT_TYPE_TIME;//按时间分割
    attr.stSplitAttr.u32TimeLenSec = 300;//5s一个视频
    attr.stSplitAttr.enSplitNameType = MUXER_SPLIT_NAME_TYPE_AUTO;
    attr.stSplitAttr.stNameAutoAttr.bTimeStampEnable = RK_TRUE;//文件命名带时间戳
    attr.stSplitAttr.stNameAutoAttr.pcBaseDir = "/mnt/sdcard";//封装视频位置  sd
    attr.stSplitAttr.stNameAutoAttr.pcPrefix = "lxy";//文件前缀
    attr.stSplitAttr.stNameAutoAttr.u16StartIdx = 0;//文件索引
    //9203_19700101000000_10.mp4

    //视频流参数
    attr.stVideoStreamParam.enCodecType = RK_CODEC_TYPE_H264;//编码格式
    attr.stVideoStreamParam.enImageType = IMAGE_TYPE_NV12;//图像格式
    attr.stVideoStreamParam.u16Fps = 30;//帧率
    attr.stVideoStreamParam.u16Level = 41;
    attr.stVideoStreamParam.u16Profile = 77;//main profile
    attr.stVideoStreamParam.u32BitRate = 1920*1080;//比特率
    attr.stVideoStreamParam.u32Width = 1920;//图像宽
    attr.stVideoStreamParam.u32Height = 1080;//图像高
    //音频流参数
    attr.stAudioStreamParam.enCodecType = RK_CODEC_TYPE_G711A;//编码格式
    attr.stAudioStreamParam.enSampFmt = RK_SAMPLE_FMT_S16;//采样格式
    attr.stAudioStreamParam.u32Channels = 1;//声道数
    attr.stAudioStreamParam.u32NbSamples = 1024;//每帧采样点个数
    attr.stAudioStreamParam.u32SampleRate = 8000;//采样率

    attr.u32MuxerId = 0;
    RK_MPI_MUXER_EnableChn(0,&attr);

    //绑定封装器和视频流
    MPP_CHN_S Vsrc;
    Vsrc.enModId = RK_ID_VENC;
    Vsrc.s32DevId = 0;
    Vsrc.s32ChnId = 2;

    MUXER_CHN_S dest;
    dest.enModId = RK_ID_MUXER;
    dest.enChnType = MUXER_CHN_TYPE_VIDEO;
    dest.s32ChnId = 0;
    RK_MPI_MUXER_Bind(&Vsrc,&dest);

    MPP_CHN_S Asrc;
    Asrc.enModId = RK_ID_AENC;
    Asrc.s32ChnId = 1;

    dest.enChnType = MUXER_CHN_TYPE_AUDIO;
    RK_MPI_MUXER_Bind(&Asrc,&dest);

    RK_MPI_MUXER_StreamStart(0);
}