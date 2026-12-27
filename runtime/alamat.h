// Alamat di main.dol Sengoku Basara 2 Heroes (RBSJ08), dicari tools/cari_simbol.py: kode SDK-nya sama persis
// dengan Rune-Frontier, variabelnya dari instruksi pada posisi yang sama.
#pragma once
#include <stdint.h>

enum : uint32_t {
    // mulai
    kMulai = 0x8000403C,            // __start
    kTumpukan = 0x80679820,         // __init_registers: r1
    kAwalSdk = 0x80358000,          // kode sebelum ini milik game, sesudahnya SDK dan pustaka

    // penjadwal
    kRunQueueBits = 0x80662988,
    kRunQueueHint = 0x80662984,
    kReschedule = 0x80662980,
    kPemanggilSaveContext = 0x80362D48,   // alamat kembali OSSaveContext di dalam SelectThread (80362C48)
    kOSWakeupThread = 0x80363A08,

    // alarm
    kAlarmQueue = 0x80662908,       // head, tail
    kGetTime = 0x80363C10,
    kInsertAlarm = 0x8035AF64,

    // layar
    kRetraceCount = 0x80662B94,
    kPreRetrace = 0x80662B68,
    kPostRetrace = 0x80662B64,
    kRetraceQueue = 0x80662B70,
    kFlushFlag = 0x80662B90,

    // grafis
    kBreakPointCB = 0x80662DBC,

    // suara
    kAXSiap = 0x80662C00,
    kAXPB = 0x80662D08,
    kAXJumlahVoice = 0x80662D14,
    kAXOutNewFrame = 0x80373D54,
    kAXOutAiCallback = 0x80373FB4,
    kAIDCallback = 0x80662BF8,
};
