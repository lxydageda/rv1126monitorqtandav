#include "netcheck.h"
volatile int g_push_enabled = 0;
int eth_is_connected()
{
    FILE *fp = fopen("/sys/class/net/eth0/carrier","r");
    if(fp == NULL)
    {
        return 0;
    }
    char buf[8] = {0};
    fgets(buf,sizeof(buf),fp);
    fclose(fp);
    if(buf[0] != '1')
    {
        return 0;
    }
    
    int ret = system("ping -c 1 -W 1 192.168.100.25 > /dev/null 2>&1");
    return ret == 0;
}

int wifi_is_connected()
{
    FILE *fp = fopen("/sys/class/net/wlan0/operstate","r");
    if(fp == NULL)
    {
        return 0;
    }
    char buf[16] = {0};
    fgets(buf,sizeof(buf),fp);
    fclose(fp);
    return buf[0] == 'u' && buf[1] == 'p';
}
 int can_push_stream()
 {
    return eth_is_connected() && wifi_is_connected();
 }