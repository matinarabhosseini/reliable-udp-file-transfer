#ifndef PACKET_HPP
#define PACKET_HPP

#include <cstdint>
#include <vector>
#include <cstring>
#include <numeric>


const uint8_t FLAG_DATA = 0x01;
const uint8_t FLAG_ACK  = 0x02;
const uint8_t FLAG_FIN  = 0x04;


struct PacketHeader {
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t length;    
    uint16_t checksum;
    uint8_t flags;
};

struct Packet {
    PacketHeader header;
    std::vector<char> payload;

    
    uint16_t calculate_checksum() const {
        uint32_t sum = 0;
        sum += header.seq_num;
        sum += header.ack_num;
        sum += header.length;
        sum += header.flags;
        
        for (char c : payload) {
            sum += static_cast<uint8_t>(c);
        }
        
        
        while (sum >> 16) {
            sum = (sum & 0xFFFF) + (sum >> 16);
        }
        return static_cast<uint16_t>(~sum);
    }

    
    std::vector<char> serialize() {
        
        header.checksum = 0; 
        header.checksum = calculate_checksum();

        std::vector<char> buffer(sizeof(PacketHeader) + payload.size());
        std::memcpy(buffer.data(), &header, sizeof(PacketHeader));
        if (!payload.empty()) {
            std::memcpy(buffer.data() + sizeof(PacketHeader), payload.data(), payload.size());
        }
        return buffer;
    }

    
    static Packet deserialize(const std::vector<char>& buffer) {
        Packet pkt;
        if (buffer.size() < sizeof(PacketHeader)) {
            return pkt; 
        }
        
        std::memcpy(&pkt.header, buffer.data(), sizeof(PacketHeader));
        
        size_t payload_size = buffer.size() - sizeof(PacketHeader);
        if (payload_size > 0) {
            pkt.payload.resize(payload_size);
            std::memcpy(pkt.payload.data(), buffer.data() + sizeof(PacketHeader), payload_size);
        }
        return pkt;
    }

    
    bool is_valid() const {
        Packet temp = *this;
        return temp.calculate_checksum() == header.checksum;
    }
};

#endif
