#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "packet.hpp"
#include "timer.hpp"
#include "logger.hpp"

using namespace std;

vector<char> readFile(const string& filename) {
    ifstream file(filename, ios::binary | ios::ate);
    if (!file.is_open()) {
        cerr << "Error: Cannot open input file" << endl;
        exit(1);
    }
    streamsize size = file.tellg();
    file.seekg(0, ios::beg);
    vector<char> buffer(size);
    if (file.read(buffer.data(), size)) {
        return buffer;
    }
    return {};
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        cerr << "Usage: ./sender <Receiver IP> <Receiver Port> <Input File>" << endl;
        return 1;
    }

    string receiver_ip = argv[1];
    int port = stoi(argv[2]);
    string input_file = argv[3];

    vector<char> file_data = readFile(input_file);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) return 1;

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    inet_pton(AF_INET, receiver_ip.c_str(), &servaddr.sin_addr);

    ofstream event_log("events.log", ios::trunc);
    ofstream cwnd_log("cwnd.csv", ios::trunc);
    cwnd_log << "Time_ms,cwnd\n";

    float cwnd = 1.0;
    float ssthresh = 16.0;
    const uint32_t RECEIVER_WINDOW = 100;
    
    uint32_t base = 0;
    uint32_t next_seq = 0;
    const size_t CHUNK_SIZE = 1024;
    
    int total_retransmissions = 0;
    int total_timeouts = 0;
    int total_fast_retransmits = 0;
    
    
    uint32_t last_ack_num = 0;
    int dup_ack_count = 0;

    std::vector<Packet> all_packets;
    size_t temp_offset = 0;
    uint32_t seq = 0;
    
    while (temp_offset < file_data.size()) {
        Packet pkt;
        pkt.header.seq_num = seq;
        pkt.header.ack_num = 0;
        pkt.header.flags = FLAG_DATA;
        size_t length = std::min(CHUNK_SIZE, file_data.size() - temp_offset);
        pkt.header.length = length;
        pkt.payload.assign(file_data.begin() + temp_offset, file_data.begin() + temp_offset + length);
        if (temp_offset + length >= file_data.size()) pkt.header.flags |= FLAG_FIN;
        all_packets.push_back(pkt);
        temp_offset += length;
        seq++;
    }

    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 10000; 
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    Timer total_timer;
    total_timer.start();
    Timer timeout_timer;
    bool timer_running = false;

    cwnd_log << "0," << cwnd << "\n";

    while (base < all_packets.size()) {
        uint32_t effective_window = min((uint32_t)RECEIVER_WINDOW, (uint32_t)cwnd);

        while (next_seq < base + effective_window && next_seq < all_packets.size()) {
            std::vector<char> serialized_pkt = all_packets[next_seq].serialize();
            sendto(sockfd, serialized_pkt.data(), serialized_pkt.size(), 0, (const struct sockaddr *) &servaddr, sizeof(servaddr));
            event_log << total_timer.elapsed_ms() << " Packet sent seq: " << next_seq << "\n";
            
            if (base == next_seq) {
                timeout_timer.start();
                timer_running = true;
            }
            next_seq++;
        }

        std::vector<char> ack_buffer(sizeof(PacketHeader));
        socklen_t len = sizeof(servaddr);
        int n = recvfrom(sockfd, ack_buffer.data(), ack_buffer.size(), 0, (struct sockaddr *) &servaddr, &len);
        
        if (n >= 0) {
            Packet ack_pkt = Packet::deserialize(ack_buffer);
            if (ack_pkt.is_valid() && (ack_pkt.header.flags & FLAG_ACK)) {
                event_log << total_timer.elapsed_ms() << " ACK received ack_num: " << ack_pkt.header.ack_num << "\n";
                
                if (ack_pkt.header.ack_num > base) {
                    
                    if (dup_ack_count >= 3) {
                        
                        cwnd = ssthresh;
                    } else {
                        
                        if (cwnd < ssthresh) cwnd += 1.0;
                        else cwnd += 1.0 / (int)cwnd;
                    }
                    
                    base = ack_pkt.header.ack_num;
                    last_ack_num = base;
                    dup_ack_count = 0; 
                    cwnd_log << total_timer.elapsed_ms() << "," << cwnd << "\n";

                    if (base == next_seq) timer_running = false;
                    else timeout_timer.start();
                    
                } else if (ack_pkt.header.ack_num == last_ack_num) {
                    
                    dup_ack_count++;
                    if (dup_ack_count == 3) {
                        total_fast_retransmits++;
                        total_retransmissions++;
                        event_log << total_timer.elapsed_ms() << " Fast Retransmit seq: " << base << "\n";
                        
                        ssthresh = cwnd / 2.0;
                        if (ssthresh < 1.0) ssthresh = 1.0;
                        cwnd = ssthresh + 3.0; 
                        cwnd_log << total_timer.elapsed_ms() << "," << cwnd << "\n";

                        
                        std::vector<char> serialized_pkt = all_packets[base].serialize();
                        sendto(sockfd, serialized_pkt.data(), serialized_pkt.size(), 0, (const struct sockaddr *) &servaddr, sizeof(servaddr));
                        
                    } else if (dup_ack_count > 3) {
                        
                        cwnd += 1.0;
                        cwnd_log << total_timer.elapsed_ms() << "," << cwnd << "\n";
                    }
                }
            }
        } else {
            if (timer_running && timeout_timer.elapsed_ms() > 1000) {
                total_timeouts++;
                total_retransmissions++;
                event_log << total_timer.elapsed_ms() << " Timeout occurred Retransmitting window\n";
                
                ssthresh = cwnd / 2.0;
                if (ssthresh < 1.0) ssthresh = 1.0;
                cwnd = 1.0;
                dup_ack_count = 0; 
                cwnd_log << total_timer.elapsed_ms() << "," << cwnd << "\n";
                
                next_seq = base;
                timeout_timer.start();
            }
        }
    }
    
    cout << "Total time: " << total_timer.elapsed_ms() << " ms" << endl;
    cout << "Total Timeouts: " << total_timeouts << endl;
    cout << "Total Fast Retransmits: " << total_fast_retransmits << endl;
    
    event_log.close();
    cwnd_log.close();
    close(sockfd);
    return 0;
}
