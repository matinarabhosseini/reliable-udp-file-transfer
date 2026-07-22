#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <random>
#include <thread>
#include <chrono>

#include "packet.hpp"
#include "logger.hpp"

using namespace std;

void appendToFile(const string& filename, const vector<char>& data) {
    ofstream file(filename, ios::binary | ios::app);
    if (!file.is_open()) {
        cerr << "Error: Cannot open output file" << endl;
        exit(1);
    }
    file.write(data.data(), data.size());
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cerr << "Usage: ./receiver <Port> <Output File> [--loss <val>] [--delay <val>]" << endl;
        return 1;
    }

    int port = stoi(argv[1]);
    string output_file = argv[2];

    
    float loss_prob = 0.0;
    int delay_ms = 0;

    
    for (int i = 3; i < argc; ++i) {
        if (string(argv[i]) == "--loss" && i + 1 < argc) {
            loss_prob = stof(argv[++i]);
        } else if (string(argv[i]) == "--delay" && i + 1 < argc) {
            delay_ms = stoi(argv[++i]);
        }
    }

    ofstream clear_file(output_file, ios::trunc);
    clear_file.close();

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        cerr << "Socket creation failed!" << endl;
        return 1;
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port);
    bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    uint32_t expected_seq = 0;
    bool connection_active = true;

    
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<float> dis(0.0, 1.0);

    while (connection_active) {
        std::vector<char> buffer(2048);
        struct sockaddr_in cliaddr;
        socklen_t len = sizeof(cliaddr);
        
        int n = recvfrom(sockfd, buffer.data(), buffer.size(), 0, (struct sockaddr *) &cliaddr, &len);
        if (n > 0) {
            
            if (loss_prob > 0.0 && dis(gen) < loss_prob) {
                Logger::log("Simulated packet drop.");
                continue; 
            }

            buffer.resize(n);
            Packet pkt = Packet::deserialize(buffer);
            
            if (pkt.is_valid()) {
                if (pkt.header.seq_num == expected_seq) {
                    if (pkt.header.length > 0) {
                        appendToFile(output_file, pkt.payload);
                    }
                    expected_seq++;
                    
                    if (pkt.header.flags & FLAG_FIN) {
                        Logger::log("FIN received. Transfer complete.");
                        connection_active = false;
                    }
                }
                
                
                if (delay_ms > 0) {
                    this_thread::sleep_for(chrono::milliseconds(delay_ms));
                }

                Packet ack_pkt;
                ack_pkt.header.seq_num = 0;
                ack_pkt.header.ack_num = expected_seq;
                ack_pkt.header.length = 0;
                ack_pkt.header.flags = FLAG_ACK;
                
                std::vector<char> serialized_ack = ack_pkt.serialize();
                sendto(sockfd, serialized_ack.data(), serialized_ack.size(), 0, (const struct sockaddr *) &cliaddr, len);
            }
        }
    }
    
    close(sockfd);
    return 0;
}
