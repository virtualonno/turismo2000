#define _svm_cur _svm_cur_hdr
#include "libsnd2_internal.h"
#undef _svm_cur

typedef struct SvmCurState {
    char tones;
    char vabId;
    char note;
    char fine;
    char voll;
    char pan;
    char prog;
    char fake_prog;
    char field_08;
    char field_09;
    char mvol;
    char mpan;
    unsigned char tone;
    char vol;
    char tpan;
    char prior;
    unsigned char center;
    char shift;
    unsigned char mode;
    char pad_13;
    short seq_sep_no;
    short vagIdx;
    short voice;
} SvmCurState;

extern SvmCurState _svm_cur;

static unsigned short _svm_ntable[12] = {
    0x8000, 0x879c, 0x8fac, 0x9837, 0xa145, 0xaadc,
    0xb504, 0xbfc8, 0xcb2f, 0xd744, 0xe411, 0xf1a1,
};

static unsigned short _svm_ftable[128] = {
    0x8000, 0x800e, 0x801d, 0x802c, 0x803b, 0x804a, 0x8058, 0x8067,
    0x8076, 0x8085, 0x8094, 0x80a3, 0x80b1, 0x80c0, 0x80cf, 0x80de,
    0x80ed, 0x80fc, 0x810b, 0x811a, 0x8129, 0x8138, 0x8146, 0x8155,
    0x8164, 0x8173, 0x8182, 0x8191, 0x81a0, 0x81af, 0x81be, 0x81cd,
    0x81dc, 0x81eb, 0x81fa, 0x8209, 0x8218, 0x8227, 0x8236, 0x8245,
    0x8254, 0x8263, 0x8272, 0x8282, 0x8291, 0x82a0, 0x82af, 0x82be,
    0x82cd, 0x82dc, 0x82eb, 0x82fa, 0x830a, 0x8319, 0x8328, 0x8337,
    0x8346, 0x8355, 0x8364, 0x8374, 0x8383, 0x8392, 0x83a1, 0x83b0,
    0x83c0, 0x83cf, 0x83de, 0x83ed, 0x83fd, 0x840c, 0x841b, 0x842a,
    0x843a, 0x8449, 0x8458, 0x8468, 0x8477, 0x8486, 0x8495, 0x84a5,
    0x84b4, 0x84c3, 0x84d3, 0x84e2, 0x84f1, 0x8501, 0x8510, 0x8520,
    0x852f, 0x853e, 0x854e, 0x855d, 0x856d, 0x857c, 0x858b, 0x859b,
    0x85aa, 0x85ba, 0x85c9, 0x85d9, 0x85e8, 0x85f8, 0x8607, 0x8617,
    0x8626, 0x8636, 0x8645, 0x8655, 0x8664, 0x8674, 0x8683, 0x8693,
    0x86a2, 0x86b2, 0x86c1, 0x86d1, 0x86e0, 0x86f0, 0x8700, 0x870f,
    0x871f, 0x872e, 0x873e, 0x874e, 0x875d, 0x876d, 0x877d, 0x878c,
};

unsigned short note2pitch(void)
{
    unsigned char shift;

    shift = _svm_cur.shift;
    if (_svm_cur.shift < 0) {
        shift = 127;
    }
    return SsPitchFromNote(_svm_cur.note, 0, _svm_cur.center, shift);
}

unsigned short note2pitch2(short note, short fine)
{
    short idx;

    idx = (_svm_cur.fake_prog * 16) + (char)_svm_cur.tone;
    return SsPitchFromNote(note, fine, _svm_tn[idx].center, _svm_tn[idx].shift);
}

unsigned short SsPitchFromNote(short note, short fine, unsigned char centre, unsigned char shift)
{
    short dfine;
    short dnote;
    short oct;
    short semi;
    unsigned long pitch;

    dfine = fine + shift;
    dnote = note + (dfine / 128) - centre;
    dfine %= 128;
    if (dfine < 0) {
        dfine += 128;
        dnote--;
        dnote += dfine / 128;
    }

    oct = (dnote / 12) - 2;
    semi = dnote % 12;
    if (semi < 0) {
        semi += 12;
        oct--;
    }

    pitch = (_svm_ntable[semi] * _svm_ftable[dfine]) >> 16;
    if (oct >= 0) {
        pitch = 0x3fff;
    } else {
        pitch += 1 << (-oct - 1);
        pitch >>= -oct;
    }

    return (unsigned short)pitch;
}
