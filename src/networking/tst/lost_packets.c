// tst: network_lost_packets, reliable packets at 50 percent loss (zox_net_lose_percent) all arrive, each once
//  - a net player sends a room 20 numbered packets, half of every packet dropped, acks too: the unacked are sent again
//  - the room queues each number once: a packet whose ack was lost comes again and isn't queued again
//  - run: bash bsh/tst.sh network_lost_packets
#define zox_tst_net_lost_count 20
static byte zox_tst_net_lost_stage = 0;
static entity zox_tst_net_lost_room = 0;
static entity zox_tst_net_lost_player = 0;
static int zox_tst_net_lost_seen[zox_tst_net_lost_count];

byte zox_tst_network_lost_packets_ready(ecs* world) {
    if (zox_tst_net_lost_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_lost_stage, &zox_tst_net_lost_room, &zox_tst_net_lost_player, 1)) {
            return 0;
        }
        zox_net_lose_percent = 50;
        const ushort port = zox_tst_network_port(world, zox_tst_net_lost_room);
        for (byte i = 0; i < zox_tst_net_lost_count; i++) {
            PacketWriter w = packet_writer_reliable(zox_packet_peer_left);
            packet_write_byte(&w, i);
            if (!net_send_reliable_from(world, zox_tst_net_lost_player, zox_tst_network_loopback, port, &w)) {
                return 1;
            }
        }
        zox_tst_net_lost_stage = 3;
    }
    if (zox_has(zox_tst_net_lost_room, PacketQueue)) {  // each one processed for one frame
        const PacketQueue* received = zox_get(zox_tst_net_lost_room, PacketQueue);
        for (size_t i = 0; i < received->count; i++) {
            const byte number = received->ptr[i].data[3];
            if (received->ptr[i].state == zox_packet_queue_process && number < zox_tst_net_lost_count) {
                zox_tst_net_lost_seen[number]++;
            }
        }
    }
    zox_tst_waiting = "all the packets to be acked";
    return zox_get(zox_tst_net_lost_player, ReliableQueue)->count == 0;
}

void zox_tst_network_lost_packets_check(ecs* world) {
    (void) world;
    zox_net_lose_percent = 0;
    int once = 0;
    for (byte i = 0; i < zox_tst_net_lost_count; i++) {
        once += zox_tst_net_lost_seen[i] == 1;
    }
    zox_tst_check(once == zox_tst_net_lost_count, "[%i] of [%i] packets arrived once", once, zox_tst_net_lost_count);
}
