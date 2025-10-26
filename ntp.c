#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>

// NTP协议相关定义
#define NTP_PORT 123
#define NTP_PACKET_SIZE 48  // NTP数据包固定长度
#define NTP_TIMESTAMP_DELTA 2208988800UL  // 1970-01-01到1900-01-01的秒数差

// NTP数据包结构
typedef struct {
    uint8_t li_vn_mode;      //  leap indicator(2) + version(3) + mode(3)
    uint8_t stratum;         // 服务器层级
    uint8_t poll;            // 轮询间隔
    uint8_t precision;       // 精度
    uint32_t root_delay;     // 根延迟
    uint32_t root_dispersion;// 根离散
    uint32_t ref_id;         // 参考ID
    uint32_t ref_timestamp[2];// 参考时间戳（秒+小数）
    uint32_t orig_timestamp[2];// 原始时间戳
    uint32_t recv_timestamp[2];// 接收时间戳
    uint32_t trans_timestamp[2];// 传输时间戳（服务器发送时间）
} ntp_packet;

int main(int argc, char *argv[]) {
    int sockfd;
    struct sockaddr_in server_addr;
    ntp_packet packet;
    socklen_t addr_len = sizeof(server_addr);
    char *ntp_server ="203.107.6.88";  // 公共NTP服务器

    // 1. 创建UDP套接字
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket创建失败");
        exit(EXIT_FAILURE);
    }

    // 2. 配置NTP服务器地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(NTP_PORT);
	//server_addr.sin_addr.s_addr = inet_addr("203.107.6.88");


    // 解析NTP服务器域名/IP
    if (inet_pton(AF_INET, ntp_server, &server_addr.sin_addr) <= 0) {
        perror("NTP服务器地址解析失败");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 3. 初始化NTP数据包
    memset(&packet, 0, NTP_PACKET_SIZE);
    // li=0（无警告）, vn=4（NTPv4）, mode=3（客户端模式）
    packet.li_vn_mode = (0 << 6) | (4 << 3) | 3;

    // 4. 发送NTP请求（UDP使用sendto）
    if (sendto(sockfd, &packet, NTP_PACKET_SIZE, 0,
               (struct sockaddr *)&server_addr, addr_len) < 0) {
        perror("发送NTP请求失败");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 5. 接收NTP响应（UDP使用recvfrom）
    if (recvfrom(sockfd, &packet, NTP_PACKET_SIZE, 0,
                 (struct sockaddr *)&server_addr, &addr_len) < 0) {
        perror("接收NTP响应失败");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 6. 解析服务器返回的时间戳（网络字节序转主机字节序）
    uint32_t secs = ntohl(packet.trans_timestamp[0]);  // 秒部分
    uint32_t frac = ntohl(packet.trans_timestamp[1]);  // 小数部分（可忽略）

    // 转换NTP时间（1900年起始）为Unix时间（1970年起始）
    time_t unix_time = secs - NTP_TIMESTAMP_DELTA;

    // 7. 打印结果

    printf("服务器时间: %s", ctime(&unix_time));  // 转换为本地时间字符串

    close(sockfd);
    return 0;
}