/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Minimal observed HTP write/read service; all other hardware is unknown. */
#include "htp.h"

#include <stddef.h>
#include <string.h>

/* r134: sorted dispatch keys of the remaining TBH configuration words (see htp.h). */
const struct cp_htp_r134_word cp_htp_r134_words[CP_HTP_R134_WORD_COUNT] = {
    {0x00000000u}, {0x00000030u}, {0x00000080u}, {0x00000090u}, {0x000000a0u}, {0x000000b0u},
    {0x000000c0u}, {0x000000d0u}, {0x000000e0u}, {0x000000f0u}, {0x00000100u}, {0x00000160u},
    {0x00000170u}, {0x00000180u}, {0x00000190u}, {0x000001a0u}, {0x000001b0u}, {0x000001c0u},
    {0x000001d0u}, {0x000001e0u}, {0x000001f0u}, {0x00000200u}, {0x00000210u}, {0x00000260u},
    {0x00000270u}, {0x000002a0u}, {0x000002b0u}, {0x000002c0u}, {0x000002d0u}, {0x000002e0u},
    {0x000002f0u}, {0x00000300u}, {0x00000320u}, {0x00000330u}, {0x00000340u}, {0x00000350u},
    {0x00000360u}, {0x00000370u}, {0x00000380u}, {0x00000390u}, {0x000003a0u}, {0x000003b0u},
    {0x000003c0u}, {0x000003d0u}, {0x000003e0u}, {0x000003f0u}, {0x00000400u}, {0x00000410u},
    {0x00000420u}, {0x00000430u}, {0x00000440u}, {0x00000450u}, {0x00000460u}, {0x00000470u},
    {0x00000480u}, {0x00000490u}, {0x000004a0u}, {0x000004b0u}, {0x000004c0u}, {0x000004d0u},
    {0x000004e0u}, {0x000004f0u}, {0x00000500u}, {0x00000510u}, {0x00000520u}, {0x00000530u},
    {0x00000540u}, {0x00000550u}, {0x00000560u}, {0x00000570u}, {0x00000580u}, {0x00000590u},
    {0x000005a0u}, {0x000005b0u}, {0x000005c0u}, {0x000005d0u}, {0x000005e0u}, {0x000005f0u},
    {0x00000600u}, {0x00000610u}, {0x00000620u}, {0x00000630u}, {0x00000640u}, {0x00000650u},
    {0x00000660u}, {0x00000670u}, {0x00000680u}, {0x00000690u}, {0x000006a0u}, {0x000006b0u},
    {0x00000720u}, {0x00000780u}, {0x00000790u}, {0x000007b0u}, {0x000007c0u}, {0x000007d0u},
    {0x000007e0u}, {0x000007f0u}, {0x00000800u}, {0x00000830u}, {0x00000880u}, {0x000008b0u},
    {0x000008d0u}, {0x000008f0u}, {0x00000960u}, {0x00000970u}, {0x00000980u}, {0x00000990u},
    {0x000009a0u}, {0x000009b0u}, {0x000009c0u}, {0x000009d0u}, {0x000009e0u}, {0x000009f0u},
    {0x00000a00u}, {0xf5400020u}, {0xf5400030u}, {0xf5400060u}, {0xf5400070u}, {0xf5400080u},
    {0xf5400090u}, {0xf54000a0u}, {0xf54000b0u}, {0xf54000c0u}, {0xf54000e0u}, {0xf54000f0u},
    {0xf5400100u}, {0xf5400110u}, {0xf5400120u}, {0xf5400130u}, {0xf5400140u}, {0xf5400150u},
    {0xf5400160u}, {0xf5400170u}, {0xf5400180u}, {0xf5400190u}, {0xf54001a0u}, {0xf54001b0u},
    {0xf54001c0u}, {0xf54001d0u}, {0xf54001e0u}, {0xf54001f0u}, {0xf5400200u}, {0xf5400210u},
    {0xf5400220u}, {0xf5400230u}, {0xf5400240u}, {0xf5400250u}, {0xf5400260u}, {0xf5400270u},
    {0xf5400280u}, {0xf5400290u}, {0xf54002a0u}, {0xf54002b0u}, {0xf54002c0u}, {0xf54002d0u},
    {0xf54002e0u}, {0xf54002f0u}, {0xf5400300u}, {0xf5400310u}, {0xf5400320u}, {0xf5400330u},
    {0xf5400340u}, {0xf5400350u}, {0xf5400360u}, {0xf5400370u}, {0xf5400380u}, {0xf5400390u},
    {0xf54003a0u}, {0xf54003b0u}, {0xf54003c0u}, {0xf54003d0u}, {0xf54003e0u}, {0xf54003f0u},
    {0xf5400400u}, {0xf5400410u}, {0xf5400420u}, {0xf5400430u}, {0xf5400440u}, {0xf5400450u},
    {0xf5400460u}, {0xf5400470u}, {0xf54004e0u}, {0xf5400540u}, {0xf5400550u}, {0xf5400570u},
    {0xf5400580u}, {0xf5400590u}, {0xf54005a0u}, {0xf54005b0u},
};

const uint8_t cp_htp_r134_windowed[CP_HTP_R134_WINDOW_COUNT] = {
    1u, 2u, 3u, 4u, 5u, 6u,
    7u, 8u, 9u, 10u, 11u, 12u,
    13u, 14u, 15u, 16u, 17u, 18u,
    19u, 20u, 21u, 22u, 23u, 24u,
    25u, 26u, 27u, 28u, 29u, 30u,
    31u, 32u, 33u, 34u, 35u, 36u,
    37u, 38u, 39u, 40u, 41u, 42u,
    43u, 44u, 45u, 46u, 47u, 48u,
    49u, 50u, 51u, 52u, 53u, 54u,
    55u, 56u, 57u, 58u, 59u, 60u,
    61u, 62u, 63u, 64u, 65u, 66u,
    67u, 68u, 69u, 70u, 71u, 72u,
    73u, 74u, 75u, 76u, 77u, 78u,
    79u, 80u, 81u, 82u, 83u, 84u,
    85u, 86u, 87u, 88u, 89u, 90u,
    91u, 92u, 93u, 94u, 95u, 96u,
    97u, 99u, 100u, 101u, 102u, 103u,
    104u, 105u, 106u, 107u, 108u, 109u,
    110u, 111u, 112u, 113u, 114u, 115u,
    116u, 117u, 118u, 119u, 120u, 121u,
    122u, 123u, 124u, 125u, 126u, 127u,
    128u, 129u, 130u, 131u, 132u, 133u,
    134u, 135u, 136u, 137u, 138u, 139u,
    140u, 141u, 142u, 143u, 144u, 145u,
    146u, 147u, 148u, 149u, 150u, 151u,
    152u, 153u, 154u, 155u, 156u, 157u,
    158u, 159u, 160u, 161u, 162u, 163u,
    164u, 165u, 166u, 167u, 168u, 169u,
    170u, 171u, 172u, 173u, 174u, 175u,
    176u, 177u, 178u, 179u, 180u, 181u,
    182u, 183u, 184u, 185u, 186u, 187u,
    188u, 189u,
};

const struct cp_htp_r136_word cp_htp_r136_words[CP_HTP_R136_WORD_COUNT] = {
    {0xf5410aa8u}, {0xf5410aacu}, {0xf5410ab0u}, {0xf5410ab4u}, {0xf5410ab8u}, {0xf5410abcu},
    {0xf5410ac0u}, {0xf5410ac4u}, {0xf5410ac8u}, {0xf5410accu}, {0xf5410ad0u}, {0xf5410ad4u},
    {0xf5410ad8u}, {0xf5410adcu}, {0xf5410ae0u}, {0xf5410ae4u}, {0xf5410ae8u}, {0xf5410aecu},
    {0xf5410af0u}, {0xf5410af4u}, {0xf5410af8u}, {0xf5410afcu}, {0xf5410b00u}, {0xf5410b04u},
    {0xf5410b08u}, {0xf5410b0cu}, {0xf5410b10u}, {0xf5410b14u}, {0xf5410b18u}, {0xf5410b1cu},
    {0xf5410b20u}, {0xf5410b24u}, {0xf5410b28u}, {0xf5410b2cu}, {0xf5410b30u}, {0xf5410b34u},
    {0xf5410b38u}, {0xf5410b3cu}, {0xf5410b40u}, {0xf5410b44u}, {0xf5410b48u}, {0xf5410b4cu},
    {0xf5410b50u}, {0xf5410b54u}, {0xf5410b58u}, {0xf5410b5cu}, {0xf5410b60u}, {0xf5410b64u},
    {0xf5410b68u}, {0xf5410b6cu}, {0xf5410b70u}, {0xf5410b74u}, {0xf5410b78u}, {0xf5410b7cu},
    {0xf5410b80u}, {0xf5410b84u}, {0xf5410b88u}, {0xf5410b8cu}, {0xf5410b90u}, {0xf5410b94u},
    {0xf5410b98u}, {0xf5410b9cu}, {0xf5410ba0u}, {0xf5410ba4u}, {0xf5410ba8u}, {0xf5410bacu},
    {0xf5410bb0u}, {0xf5410bb4u}, {0xf5410bb8u}, {0xf5410bbcu},
};

int cp_htp_r136_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R136_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r136_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r138_word cp_htp_r138_words[CP_HTP_R138_WORD_COUNT] = {
    {0xf3411000u}, {0xf3411008u}, {0xf3411010u}, {0xf3411018u},
};

int cp_htp_r138_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R138_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r138_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r142_word cp_htp_r142_words[CP_HTP_R142_WORD_COUNT] = {
    {0xf3511000u}, {0xf3511008u}, {0xf3511010u}, {0xf3511018u},
};

int cp_htp_r142_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R142_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r142_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r144_word cp_htp_r144_words[CP_HTP_R144_WORD_COUNT] = {
    {0xf3c11000u}, {0xf3c11008u}, {0xf3c11010u}, {0xf3c11018u},
};

int cp_htp_r144_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R144_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r144_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r145_word cp_htp_r145_words[CP_HTP_R145_WORD_COUNT] = {
    {0xf3822000u}, {0xf3822008u}, {0xf3822010u}, {0xf3822018u},
};

int cp_htp_r145_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R145_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r145_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r149_word cp_htp_r149_words[CP_HTP_R149_WORD_COUNT] = {
    {0xf3922000u}, {0xf3922008u}, {0xf3922010u}, {0xf3922018u},
};

int cp_htp_r149_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R149_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r149_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r151_word cp_htp_r151_words[CP_HTP_R151_WORD_COUNT] = {
    {0xf3c22000u}, {0xf3c22008u}, {0xf3c22010u}, {0xf3c22018u},
};

int cp_htp_r151_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R151_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r151_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r152_word cp_htp_r152_words[CP_HTP_R152_WORD_COUNT] = {
    {0xf3832000u}, {0xf3832008u}, {0xf3832010u}, {0xf3832018u},
};

int cp_htp_r152_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R152_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r152_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r154_word cp_htp_r154_words[CP_HTP_R154_WORD_COUNT] = {
    {0xf3932000u}, {0xf3932008u}, {0xf3932010u}, {0xf3932018u},
};

int cp_htp_r154_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R154_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r154_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r156_word cp_htp_r156_words[CP_HTP_R156_WORD_COUNT] = {
    {0xf3c32000u}, {0xf3c32008u}, {0xf3c32010u}, {0xf3c32018u},
};

int cp_htp_r156_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R156_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r156_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r160_word cp_htp_r160_words[CP_HTP_R160_WORD_COUNT] = {
    {0xf3582000u}, {0xf3582008u}, {0xf3582010u}, {0xf3582018u},
};

int cp_htp_r160_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R160_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r160_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r158_word cp_htp_r158_words[CP_HTP_R158_WORD_COUNT] = {
    {0xf3580000u}, {0xf3580008u}, {0xf3580010u}, {0xf3580018u},
};

int cp_htp_r158_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R158_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r158_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r157_word cp_htp_r157_words[CP_HTP_R157_WORD_COUNT] = {
    {0xf5408040u}, {0xf5408044u}, {0xf5408048u},
};

int cp_htp_r157_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R157_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r157_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r161_word cp_htp_r161_words[CP_HTP_R161_WORD_COUNT] = {
    {0xf3480000u}, {0xf3480010u},
};

int cp_htp_r161_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R161_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r161_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r163_word cp_htp_r163_words[CP_HTP_R163_WORD_COUNT] = {
    {0xf3480038u}, {0xf3480070u},
};

int cp_htp_r163_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R163_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r163_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r164_word cp_htp_r164_words[CP_HTP_R164_WORD_COUNT] = {
    {0xf3481004u}, {0xf3481060u},
};

int cp_htp_r164_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R164_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r164_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r165_word cp_htp_r165_words[CP_HTP_R165_WORD_COUNT] = {
    {0xf3481040u}, {0xf3481044u},
};

int cp_htp_r165_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R165_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r165_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r168_word cp_htp_r168_words[CP_HTP_R168_WORD_COUNT] = {
    {0xf3481050u}, {0xf3481054u},
};

int cp_htp_r168_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R168_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r168_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r166_word cp_htp_r166_words[CP_HTP_R166_WORD_COUNT] = {
    {0xf3481048u},
};

int cp_htp_r166_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R166_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r166_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r169_word cp_htp_r169_words[CP_HTP_R169_WORD_COUNT] = {
    {0xf348103cu},
};

int cp_htp_r169_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R169_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r169_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r170_word cp_htp_r170_words[CP_HTP_R170_WORD_COUNT] = {
    {0xf3481038u},
};

int cp_htp_r170_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R170_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r170_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

const struct cp_htp_r171_word cp_htp_r171_words[CP_HTP_R171_WORD_COUNT] = {
    {0xf348108cu},
};

int cp_htp_r171_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R171_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r171_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

int cp_htp_r134_index(uint32_t key)
{
    unsigned lo = 0;
    unsigned hi = CP_HTP_R134_WORD_COUNT;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2u;
        uint32_t probe = cp_htp_r134_words[mid].key;
        if (probe == key) {
            return (int)mid;
        }
        if (probe < key) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return -1;
}

int cp_htp_init(struct cp_htp *s)
{
    if (s == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    memset(s, 0, sizeof(*s));
    return CP_HTP_OK;
}

/* Map an offset onto one word (0 SEL, 1 OFST, 2 PERIOD, 3 WINDOW, 4 HSMODE, 5 HSPERIOD)
 * of MTG group *group, or return false outside the two group windows. g9 OFST
 * (0xf5410164) is delivered through the DMYVBB0 SEL window but is the last SEL-pair word. */
static bool cp_htp_mtg_group_lookup(uint32_t offset, unsigned *group, unsigned *word)
{
    uint32_t sel = offset - (CP_HTP_MTG_GROUP_SEL_WINDOW_BASE - CP_HTP_WINDOW_BASE);
    uint32_t period = offset - (CP_HTP_MTG_GROUP_PERIOD_WINDOW_BASE - CP_HTP_WINDOW_BASE);

    if (sel < 8u * CP_HTP_MTG_GROUPS && (sel & 3u) == 0u) {
        *group = sel / 8u;
        *word = (sel & 4u) ? 1u : 0u;
        return true;
    }
    if (period < 16u * CP_HTP_MTG_GROUPS && (period & 3u) == 0u) {
        *group = period / 16u;
        *word = 2u + (period % 16u) / 4u;
        return true;
    }
    return false;
}

static uint32_t cp_htp_mtg_group_mask(unsigned group, unsigned word)
{
    static const uint32_t wide[6] = {0x0003000fu, 0x8fffffffu, 0x8fffffffu,
                                     0x0fffffffu, 0x003f003fu, 0x0fffffffu};
    static const uint32_t narrow[6] = {0x0003000fu, 0x83ffffffu, 0x83ffffffu,
                                       0x03ffffffu, 0x003f003fu, 0x03ffffffu};

    return group < 2u ? wide[word] : narrow[word];
}

static bool cp_htp_bit_table_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    static const uint32_t offsets[4] = {
        CP_HTP_BIT_TABLE_828_OFFSET, CP_HTP_BIT_TABLE_82C_OFFSET,
        CP_HTP_BIT_TABLE_830_OFFSET, CP_HTP_BIT_TABLE_834_OFFSET,
    };
    static const uint32_t masks[4] = {
        CP_HTP_BIT_TABLE_828_MASK, CP_HTP_BIT_TABLE_82C_MASK,
        CP_HTP_BIT_TABLE_830_MASK, CP_HTP_BIT_TABLE_834_MASK,
    };

    for (unsigned i = 0; i < 4u; i++) {
        if (offset == offsets[i]) {
            *index = i;
            *mask = masks[i];
            return true;
        }
    }
    return false;
}

/* r128: five contiguous JPEG_IEC_MTG syncsel words at 0xf5410bc0..0xf5410bd0. */
static bool cp_htp_mtg_jpeg_iec_lookup(uint32_t offset, unsigned *word)
{
    uint32_t rel = offset - CP_HTP_MTG_JPEG_IEC_SYNCSEL_OFFSET;

    if (rel < CP_HTP_MTG_JPEG_IEC_SYNCSEL_WINDOW_SIZE && (rel & 3u) == 0u) {
        *word = rel / 4u;
        return true;
    }
    return false;
}

static bool cp_htp_vfc_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    switch (offset) {
    case CP_HTP_VFC_CONTROL_OFFSET: *index = 0u; *mask = CP_HTP_VFC_CONTROL_MASK; return true;
    case CP_HTP_VFC_EN_OFFSET: *index = 1u; *mask = CP_HTP_VFC_EN_MASK; return true;
    case CP_HTP_VFC_RESET_OFFSET: *index = 2u; *mask = CP_HTP_VFC_RESET_MASK; return true;
    default: return false;
    }
}

static bool cp_htp_r67_lookup(uint32_t offset, unsigned *index, uint32_t *mask)
{
    static const uint32_t masks[26] = {
        CP_HTP_VPH_PNL_SEL_MASK, CP_HTP_VPH_PNL_OFST_MASK,
        CP_HTP_VPH_PNL_PERIOD_MASK, CP_HTP_VPH_PNL_WINDOW_MASK,
        CP_HTP_DMYVBB1_SEL_MASK, CP_HTP_DMYVBB1_OFST_MASK,
        CP_HTP_DMYVBB1_PERIOD_MASK, CP_HTP_DMYVBB1_WINDOW_MASK,
        CP_HTP_DMYVBB1_HSMODE_MASK, CP_HTP_DMYVBB1_HSPERIOD_MASK,
        CP_HTP_FCS_SEL_MASK, CP_HTP_FCS_OFST_MASK,
        CP_HTP_FCS_PERIOD_MASK, CP_HTP_FCS_WINDOW_MASK,
        CP_HTP_FCS_5000_MASK, CP_HTP_REG818_MASK,
        CP_HTP_VPH_LINE_SEL_MASK, CP_HTP_VPH_LINE_OFST_MASK,
        CP_HTP_VPH_LINE_PERIOD_MASK, CP_HTP_VPH_LINE_WINDOW_MASK,
        CP_HTP_DMYVBB2_SEL_MASK, CP_HTP_DMYVBB2_OFST_MASK,
        CP_HTP_DMYVBB2_PERIOD_MASK, CP_HTP_DMYVBB2_WINDOW_MASK,
        CP_HTP_DMYVBB2_HSMODE_MASK, CP_HTP_DMYVBB2_HSPERIOD_MASK,
    };
    unsigned i;

    switch (offset) {
    case CP_HTP_VPH_PNL_SEL_OFFSET: i = 0u; break;
    case CP_HTP_VPH_PNL_OFST_OFFSET: i = 1u; break;
    case CP_HTP_VPH_PNL_PERIOD_OFFSET: i = 2u; break;
    case CP_HTP_VPH_PNL_WINDOW_OFFSET: i = 3u; break;
    case CP_HTP_DMYVBB1_SEL_OFFSET: i = 4u; break;
    case CP_HTP_DMYVBB1_OFST_OFFSET: i = 5u; break;
    case CP_HTP_DMYVBB1_PERIOD_OFFSET: i = 6u; break;
    case CP_HTP_DMYVBB1_WINDOW_OFFSET: i = 7u; break;
    case CP_HTP_DMYVBB1_HSMODE_OFFSET: i = 8u; break;
    case CP_HTP_DMYVBB1_HSPERIOD_OFFSET: i = 9u; break;
    case CP_HTP_FCS_SEL_OFFSET: i = 10u; break;
    case CP_HTP_FCS_OFST_OFFSET: i = 11u; break;
    case CP_HTP_FCS_PERIOD_OFFSET: i = 12u; break;
    case CP_HTP_FCS_WINDOW_OFFSET: i = 13u; break;
    case CP_HTP_FCS_5000_OFFSET: i = 14u; break;
    case CP_HTP_REG818_OFFSET: i = 15u; break;
    case CP_HTP_VPH_LINE_SEL_OFFSET: i = 16u; break;
    case CP_HTP_VPH_LINE_OFST_OFFSET: i = 17u; break;
    case CP_HTP_VPH_LINE_PERIOD_OFFSET: i = 18u; break;
    case CP_HTP_VPH_LINE_WINDOW_OFFSET: i = 19u; break;
    case CP_HTP_DMYVBB2_SEL_OFFSET: i = 20u; break;
    case CP_HTP_DMYVBB2_OFST_OFFSET: i = 21u; break;
    case CP_HTP_DMYVBB2_PERIOD_OFFSET: i = 22u; break;
    case CP_HTP_DMYVBB2_WINDOW_OFFSET: i = 23u; break;
    case CP_HTP_DMYVBB2_HSMODE_OFFSET: i = 24u; break;
    case CP_HTP_DMYVBB2_HSPERIOD_OFFSET: i = 25u; break;
    default: return false;
    }
    *index = i;
    *mask = masks[i];
    return true;
}

/* MTG_LNZCV and ZPD do not share the regular groups' address stride. */
static bool cp_htp_mtg_special_lookup(uint32_t offset, unsigned *group, unsigned *word)
{
    switch (offset) {
    case CP_HTP_MTG_LNZCV_SEL_OFFSET: *group = 0u; *word = 0u; return true;
    case CP_HTP_MTG_LNZCV_OFST_OFFSET: *group = 0u; *word = 1u; return true;
    case CP_HTP_MTG_LNZCV_PERIOD_OFFSET: *group = 0u; *word = 2u; return true;
    case CP_HTP_MTG_LNZCV_WINDOW_OFFSET: *group = 0u; *word = 3u; return true;
    case CP_HTP_MTG_ZPD_SEL_OFFSET: *group = 1u; *word = 0u; return true;
    case CP_HTP_MTG_ZPD_OFST_OFFSET: *group = 1u; *word = 1u; return true;
    case CP_HTP_MTG_ZPD_PERIOD_OFFSET: *group = 1u; *word = 2u; return true;
    case CP_HTP_MTG_ZPD_WINDOW_OFFSET: *group = 1u; *word = 3u; return true;
    case CP_HTP_MTG_ZPD_HSMODE_OFFSET: *group = 1u; *word = 4u; return true;
    case CP_HTP_MTG_ZPD_HSPERIOD_OFFSET: *group = 1u; *word = 5u; return true;
    default: return false;
    }
}

static uint32_t cp_htp_mtg_special_mask(unsigned group, unsigned word)
{
    static const uint32_t masks[CP_HTP_MTG_SPECIAL_GROUPS][6] = {
        {CP_HTP_MTG_LNZCV_SEL_MASK, CP_HTP_MTG_LNZCV_OFST_MASK,
         CP_HTP_MTG_LNZCV_PERIOD_MASK, CP_HTP_MTG_LNZCV_WINDOW_MASK, 0u, 0u},
        {CP_HTP_MTG_ZPD_SEL_MASK, CP_HTP_MTG_ZPD_OFST_MASK,
         CP_HTP_MTG_ZPD_PERIOD_MASK, CP_HTP_MTG_ZPD_WINDOW_MASK,
         CP_HTP_MTG_ZPD_HSMODE_MASK, CP_HTP_MTG_ZPD_HSPERIOD_MASK},
    };

    return masks[group][word];
}

static bool cp_htp_selector_lookup(uint32_t key, unsigned *row, unsigned *column)
{
    if (key & 3u) {
        return false;
    }
    for (unsigned i = 1; i <= CP_HTP_SELECTOR_COUNT; i++) {
        uint32_t lo = CP_HTP_SELECTOR_LOW(i);  /* absolute */
        uint32_t hi = CP_HTP_SELECTOR_HIGH(i); /* core offset */

        if (key >= lo && key < lo + 12u) {
            *column = (key - lo) / 4u;
        } else if (key >= hi && key < hi + 8u) {
            *column = 3u + (key - hi) / 4u;
        } else {
            continue;
        }
        *row = i - 1u;
        return true;
    }
    return false;
}

int cp_htp_read(const struct cp_htp *s, uint32_t offset, uint32_t *out)
{
    unsigned row, column;

    if (s == NULL || out == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    if (cp_htp_selector_lookup(offset, &row, &column)) {
        *out = s->selector[row][column];
        return CP_HTP_OK;
    }
    /* r104: selector-118 opaque words. 0xf54004f4 lies below CP_HTP_WINDOW_BASE and is dispatched by its
     * absolute address, before every window-relative lookup (an unsigned core offset would underflow). */
    if (offset == CP_HTP_WORD_04F4_ADDRESS) {
        *out = s->word_04f4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF4_OFFSET) {
        *out = s->word_0cf4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F8_ADDRESS) {
        *out = s->word_04f8;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF0_OFFSET) {
        *out = s->word_0cf0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F0_ADDRESS) {
        *out = s->word_04f0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D0_OFFSET) {
        if (!s->reg5d0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5d0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D4_OFFSET) {
        if (!s->reg5d4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5d4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E0_OFFSET) {
        if (!s->reg5e0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5e0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E4_OFFSET) {
        if (!s->reg5e4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->reg5e4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD4_OFFSET) {
        if (!s->regdd4_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->regdd4;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD0_OFFSET) {
        if (!s->regdd0_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->regdd0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8030_OFFSET) {
        *out = s->reg8030;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8034_OFFSET) {
        *out = s->reg8034;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8038_OFFSET) {
        *out = s->frcrtg2;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_OFFSET) {
        *out = s->mtg_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_HD_PERIOD_OFFSET) {
        if (!s->mtg_sel_hd_period_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_sel_hd_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_24_PERIOD_OFFSET) {
        if (!s->mtg_sel_24_period_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_sel_24_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_DET_OFFSET) {
        *out = s->mtg_ref_det;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_HD_OFFSET) {
        if (!s->mtg_ref_hd_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_ref_hd;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_24_OFFSET) {
        if (!s->mtg_ref_24_initialized) {
            return CP_HTP_ERR_UNINITIALIZED;
        }
        *out = s->mtg_ref_24;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_SEL_OFFSET) {
        *out = s->mtg_cdc_recv_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_OFST_OFFSET) {
        *out = s->mtg_cdc_recv_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET) {
        *out = s->mtg_syn_recv_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET) {
        *out = s->mtg_syn_recv_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET) {
        *out = s->mtg_syn_recv_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_recv_hsperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_SEL_OFFSET) {
        *out = s->mtg_cdc_abb_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_OFST_OFFSET) {
        *out = s->mtg_cdc_abb_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_SEL_OFFSET) {
        *out = s->mtg_cdc_aud_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_OFST_OFFSET) {
        *out = s->mtg_cdc_aud_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_0_OFFSET) {
        *out = s->mtg_syn_finv_0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET) {
        *out = s->mtg_syn_aud_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET) {
        *out = s->mtg_syn_aud_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET) {
        *out = s->mtg_syn_aud_halfperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET) {
        *out = s->mtg_cdc_dmyvbb3_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET) {
        *out = s->mtg_cdc_dmyvbb3_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb3_hsperiod;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET) {
        *out = s->mtg_syn_abb_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET) {
        *out = s->mtg_syn_abb_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET) {
        *out = s->mtg_syn_reglt1_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET) {
        *out = s->mtg_syn_reglt1_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET) {
        *out = s->mtg_cdc_dmyvbb0_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET) {
        *out = s->mtg_cdc_dmyvbb0_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET) {
        *out = s->mtg_cdc_reglt1_sel;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET) {
        *out = s->mtg_cdc_reglt1_ofst;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_1_OFFSET) {
        *out = s->mtg_syn_finv_1;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_0_OFFSET) {
        *out = s->mtg_syn_async_0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_1_OFFSET) {
        *out = s->mtg_syn_async_1;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_2_OFFSET) {
        *out = s->mtg_syn_async_2;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_period;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_window;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_hsmode;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET) {
        *out = s->mtg_syn_dmyvbb0_hsperiod;
        return CP_HTP_OK;
    }
    unsigned group, word;
    if (cp_htp_mtg_group_lookup(offset, &group, &word)) {
        *out = s->mtg_group[group][word];
        return CP_HTP_OK;
    }
    if (cp_htp_mtg_special_lookup(offset, &group, &word)) {
        *out = s->mtg_special[group][word];
        return CP_HTP_OK;
    }
    unsigned jpeg_word;
    if (cp_htp_mtg_jpeg_iec_lookup(offset, &jpeg_word)) {
        *out = s->mtg_jpeg_iec_syncsel[jpeg_word];
        return CP_HTP_OK;
    }
    unsigned index;
    uint32_t mask;
    if (cp_htp_bit_table_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->bit_table[index];
        return CP_HTP_OK;
    }
    if (cp_htp_r67_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->r67[index];
        return CP_HTP_OK;
    }
    if (cp_htp_vfc_lookup(offset, &index, &mask)) {
        (void)mask;
        *out = s->vfc[index];
        return CP_HTP_OK;
    }
    /* r79: opaque full-width selector-102 words; the stored value is returned as is. */
    if (offset == CP_HTP_WORD_0610_OFFSET) {
        *out = s->word_0610;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E10_OFFSET) {
        *out = s->word_0e10;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0620_OFFSET) {
        *out = s->word_0620;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0630_OFFSET) {
        *out = s->word_0630;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E20_OFFSET) {
        *out = s->word_0e20;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E30_OFFSET) {
        *out = s->word_0e30;
        return CP_HTP_OK;
    }
    /* r107: selector-1 opaque full-width storage at 0xf5400e00/0xf5400600. */
    if (offset == CP_HTP_WORD_0E00_OFFSET) {
        *out = s->word_0e00;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0600_OFFSET) {
        *out = s->word_0600;
        return CP_HTP_OK;
    }
    /* r130: selector-19 opaque full-width storage at 0xf54008d0/0xf54000d0. */
    if (offset == CP_HTP_WORD_08D0_OFFSET) {
        *out = s->word_08d0;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_00D0_ADDRESS) {
        *out = s->word_00d0;
        return CP_HTP_OK;
    }
    /* r131: selector-93 opaque full-width storage at 0xf5400810/0xf5400010. */
    if (offset == CP_HTP_WORD_0810_OFFSET) {
        *out = s->word_0810;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0010_ADDRESS) {
        *out = s->word_0010;
        return CP_HTP_OK;
    }
    /* r132: selector-21 opaque full-width storage at 0xf5400840/0xf5400040. */
    if (offset == CP_HTP_WORD_0840_OFFSET) {
        *out = s->word_0840;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0040_ADDRESS) {
        *out = s->word_0040;
        return CP_HTP_OK;
    }
    /* r133: selector-22 opaque full-width storage at 0xf5400850/0xf5400050. */
    if (offset == CP_HTP_WORD_0850_OFFSET) {
        *out = s->word_0850;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0050_ADDRESS) {
        *out = s->word_0050;
        return CP_HTP_OK;
    }
    /* r136: second TBH table BFI target words (sorted absolute-address key table). */
    {
        int index = cp_htp_r136_index(offset);
        if (index >= 0) {
            *out = s->r136[index];
            return CP_HTP_OK;
        }
    }
    /* r138: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r138_index(offset);
        if (index >= 0) {
            *out = s->r138[index];
            return CP_HTP_OK;
        }
    }
    /* r142: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r142_index(offset);
        if (index >= 0) {
            *out = s->r142[index];
            return CP_HTP_OK;
        }
    }
    /* r144: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r144_index(offset);
        if (index >= 0) {
            *out = s->r144[index];
            return CP_HTP_OK;
        }
    }
    /* r145: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r145_index(offset);
        if (index >= 0) {
            *out = s->r145[index];
            return CP_HTP_OK;
        }
    }
    /* r149: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r149_index(offset);
        if (index >= 0) {
            *out = s->r149[index];
            return CP_HTP_OK;
        }
    }
    /* r151: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r151_index(offset);
        if (index >= 0) {
            *out = s->r151[index];
            return CP_HTP_OK;
        }
    }
    /* r152: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r152_index(offset);
        if (index >= 0) {
            *out = s->r152[index];
            return CP_HTP_OK;
        }
    }
    /* r154: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r154_index(offset);
        if (index >= 0) {
            *out = s->r154[index];
            return CP_HTP_OK;
        }
    }
    /* r156: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r156_index(offset);
        if (index >= 0) {
            *out = s->r156[index];
            return CP_HTP_OK;
        }
    }
    /* r160: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r160_index(offset);
        if (index >= 0) {
            *out = s->r160[index];
            return CP_HTP_OK;
        }
    }
    /* r158: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r158_index(offset);
        if (index >= 0) {
            *out = s->r158[index];
            return CP_HTP_OK;
        }
    }
    /* r157: three packed-LSB words (sorted absolute-address key table). */
    {
        int index = cp_htp_r157_index(offset);
        if (index >= 0) {
            *out = s->r157[index];
            return CP_HTP_OK;
        }
    }
    /* r161: two Thumb RMW words (sorted absolute-address key table). */
    {
        int index = cp_htp_r161_index(offset);
        if (index >= 0) {
            *out = s->r161[index];
            return CP_HTP_OK;
        }
    }
    /* r163: two Thumb configuration words (sorted absolute-address key table). */
    {
        int index = cp_htp_r163_index(offset);
        if (index >= 0) {
            *out = s->r163[index];
            return CP_HTP_OK;
        }
    }
    /* r164: two Thumb configuration words (sorted absolute-address key table). */
    {
        int index = cp_htp_r164_index(offset);
        if (index >= 0) {
            *out = s->r164[index];
            return CP_HTP_OK;
        }
    }
    /* r165: two Thumb RMW/read words (sorted absolute-address key table). */
    {
        int index = cp_htp_r165_index(offset);
        if (index >= 0) {
            *out = s->r165[index];
            return CP_HTP_OK;
        }
    }
    /* r168: two Thumb store words (sorted absolute-address key table). */
    {
        int index = cp_htp_r168_index(offset);
        if (index >= 0) {
            *out = s->r168[index];
            return CP_HTP_OK;
        }
    }
    /* r166: single Thumb BFI RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r166_index(offset);
        if (index >= 0) {
            *out = s->r166[index];
            return CP_HTP_OK;
        }
    }
    /* r169: single Thumb BIC RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r169_index(offset);
        if (index >= 0) {
            *out = s->r169[index];
            return CP_HTP_OK;
        }
    }
    /* r170: single Thumb BIC RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r170_index(offset);
        if (index >= 0) {
            *out = s->r170[index];
            return CP_HTP_OK;
        }
    }
    /* r171: single Thumb ORR RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r171_index(offset);
        if (index >= 0) {
            *out = s->r171[index];
            return CP_HTP_OK;
        }
    }
    /* r134: remaining TBH configuration words (sorted key table). */
    {
        int index = cp_htp_r134_index(offset);
        if (index >= 0) {
            *out = s->r134[index];
            return CP_HTP_OK;
        }
    }
    if (offset == CP_HTP_STROBE0000_OFFSET) {
        *out = s->strobe0000;
        return CP_HTP_OK;
    }
    return CP_HTP_ERR_ACCESS;
}

int cp_htp_write(struct cp_htp *s, uint32_t offset, uint32_t value)
{
    unsigned row, column;

    if (s == NULL) {
        return CP_HTP_ERR_ACCESS;
    }
    if (cp_htp_selector_lookup(offset, &row, &column)) {
        s->selector[row][column] = value;
        return CP_HTP_OK;
    }
    /* r104: opaque full-width storage; 0xf54004f4 by absolute address, 0xf5400cf4 by core offset. */
    if (offset == CP_HTP_WORD_04F4_ADDRESS) {
        s->word_04f4 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF4_OFFSET) {
        s->word_0cf4 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F8_ADDRESS) {
        s->word_04f8 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0CF0_OFFSET) {
        s->word_0cf0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_04F0_ADDRESS) {
        s->word_04f0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D0_OFFSET) {
        s->reg5d0 = value;
        s->reg5d0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5D4_OFFSET) {
        s->reg5d4 = value;
        s->reg5d4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E0_OFFSET) {
        s->reg5e0 = value;
        s->reg5e0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG5E4_OFFSET) {
        s->reg5e4 = value;
        s->reg5e4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD4_OFFSET) {
        s->regdd4 = value;
        s->regdd4_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REGDD0_OFFSET) {
        s->regdd0 = value;
        s->regdd0_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8030_OFFSET) {
        if (value & ~CP_HTP_REG8030_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->reg8030 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8034_OFFSET) {
        if (value & ~CP_HTP_REG8034_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->reg8034 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_REG8038_OFFSET) {
        if (value & ~CP_HTP_FRCRTG2_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->frcrtg2 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_HD_PERIOD_OFFSET) {
        s->mtg_sel_hd_period = value;
        s->mtg_sel_hd_period_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SEL_24_PERIOD_OFFSET) {
        s->mtg_sel_24_period = value;
        s->mtg_sel_24_period_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_DET_OFFSET) {
        if (value & ~CP_HTP_MTG_REF_DET_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_ref_det = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_HD_OFFSET) {
        s->mtg_ref_hd = value;
        s->mtg_ref_hd_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_REF_24_OFFSET) {
        s->mtg_ref_24 = value;
        s->mtg_ref_24_initialized = true;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_RECV_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_recv_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_RECV_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_RECV_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_recv_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_RECV_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_RECV_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_recv_hsperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_ABB_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_abb_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_ABB_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_ABB_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_abb_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_AUD_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_aud_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_AUD_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_AUD_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_aud_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_0_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_FINV_0_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_finv_0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_AUD_HALFPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_AUD_HALFPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_aud_halfperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB3_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb3_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB3_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB3_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb3_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB3_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb3_hsperiod = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ABB_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_abb_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ABB_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ABB_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_abb_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_REGLT1_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_reglt1_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_REGLT1_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_REGLT1_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_reglt1_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB0_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb0_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_DMYVBB0_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_DMYVBB0_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_dmyvbb0_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_SEL_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_REGLT1_SEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_reglt1_sel = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_CDC_REGLT1_OFST_OFFSET) {
        if (value & ~CP_HTP_MTG_CDC_REGLT1_OFST_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_cdc_reglt1_ofst = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_FINV_1_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_FINV_1_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_finv_1 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_0_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_0_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_1_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_1_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_1 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_ASYNC_2_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_ASYNC_2_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_async_2 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_PERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_PERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_period = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_WINDOW_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_WINDOW_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_window = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSMODE_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_HSMODE_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_hsmode = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_OFFSET) {
        if (value & ~CP_HTP_MTG_SYN_DMYVBB0_HSPERIOD_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_syn_dmyvbb0_hsperiod = value;
        return CP_HTP_OK;
    }
    unsigned group, word;
    if (cp_htp_mtg_group_lookup(offset, &group, &word)) {
        if (value & ~cp_htp_mtg_group_mask(group, word)) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_group[group][word] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_mtg_special_lookup(offset, &group, &word)) {
        if (value & ~cp_htp_mtg_special_mask(group, word)) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_special[group][word] = value;
        return CP_HTP_OK;
    }
    unsigned jpeg_word;
    if (cp_htp_mtg_jpeg_iec_lookup(offset, &jpeg_word)) {
        if (value & ~CP_HTP_MTG_JPEG_IEC_SYNCSEL_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->mtg_jpeg_iec_syncsel[jpeg_word] = value;
        return CP_HTP_OK;
    }
    unsigned index;
    uint32_t mask;
    if (cp_htp_bit_table_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        s->bit_table[index] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_r67_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        /* Only the literal 3 store is proven for FCS's opaque 0x5000 word. */
        if (index == 14u && value != 3u) {
            return CP_HTP_ERR_ACCESS;
        }
        s->r67[index] = value;
        return CP_HTP_OK;
    }
    if (cp_htp_vfc_lookup(offset, &index, &mask)) {
        if (value & ~mask) {
            return CP_HTP_ERR_ACCESS;
        }
        s->vfc[index] = value;
        return CP_HTP_OK;
    }
    /* r79: opaque storage; the value is neither masked nor interpreted (#662/#663). */
    if (offset == CP_HTP_WORD_0610_OFFSET) {
        s->word_0610 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E10_OFFSET) {
        s->word_0e10 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0620_OFFSET) {
        s->word_0620 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0630_OFFSET) {
        s->word_0630 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E20_OFFSET) {
        s->word_0e20 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0E30_OFFSET) {
        s->word_0e30 = value;
        return CP_HTP_OK;
    }
    /* r107: selector-1 opaque full-width storage at 0xf5400e00/0xf5400600. */
    if (offset == CP_HTP_WORD_0E00_OFFSET) {
        s->word_0e00 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0600_OFFSET) {
        s->word_0600 = value;
        return CP_HTP_OK;
    }
    /* r130: selector-19 opaque full-width storage at 0xf54008d0/0xf54000d0. */
    if (offset == CP_HTP_WORD_08D0_OFFSET) {
        s->word_08d0 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_00D0_ADDRESS) {
        s->word_00d0 = value;
        return CP_HTP_OK;
    }
    /* r131: selector-93 opaque full-width storage at 0xf5400810/0xf5400010. */
    if (offset == CP_HTP_WORD_0810_OFFSET) {
        s->word_0810 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0010_ADDRESS) {
        s->word_0010 = value;
        return CP_HTP_OK;
    }
    /* r132: selector-21 opaque full-width storage at 0xf5400840/0xf5400040. */
    if (offset == CP_HTP_WORD_0840_OFFSET) {
        s->word_0840 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0040_ADDRESS) {
        s->word_0040 = value;
        return CP_HTP_OK;
    }
    /* r133: selector-22 opaque full-width storage at 0xf5400850/0xf5400050. */
    if (offset == CP_HTP_WORD_0850_OFFSET) {
        s->word_0850 = value;
        return CP_HTP_OK;
    }
    if (offset == CP_HTP_WORD_0050_ADDRESS) {
        s->word_0050 = value;
        return CP_HTP_OK;
    }
    /* r136: second TBH table BFI target words (sorted absolute-address key table). */
    {
        int index = cp_htp_r136_index(offset);
        if (index >= 0) {
            s->r136[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r138: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r138_index(offset);
        if (index >= 0) {
            s->r138[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r142: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r142_index(offset);
        if (index >= 0) {
            s->r142[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r144: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r144_index(offset);
        if (index >= 0) {
            s->r144[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r145: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r145_index(offset);
        if (index >= 0) {
            s->r145[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r149: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r149_index(offset);
        if (index >= 0) {
            s->r149[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r151: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r151_index(offset);
        if (index >= 0) {
            s->r151[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r152: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r152_index(offset);
        if (index >= 0) {
            s->r152[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r154: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r154_index(offset);
        if (index >= 0) {
            s->r154[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r156: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r156_index(offset);
        if (index >= 0) {
            s->r156[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r160: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r160_index(offset);
        if (index >= 0) {
            s->r160[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r158: first-base descriptor helper words (sorted absolute-address key table). */
    {
        int index = cp_htp_r158_index(offset);
        if (index >= 0) {
            s->r158[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r157: three packed-LSB words (sorted absolute-address key table). */
    {
        int index = cp_htp_r157_index(offset);
        if (index >= 0) {
            s->r157[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r161: two Thumb RMW words (sorted absolute-address key table). */
    {
        int index = cp_htp_r161_index(offset);
        if (index >= 0) {
            s->r161[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r163: two Thumb configuration words (sorted absolute-address key table). */
    {
        int index = cp_htp_r163_index(offset);
        if (index >= 0) {
            s->r163[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r164: two Thumb configuration words (sorted absolute-address key table). */
    {
        int index = cp_htp_r164_index(offset);
        if (index >= 0) {
            s->r164[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r165: two Thumb RMW/read words (sorted absolute-address key table). */
    {
        int index = cp_htp_r165_index(offset);
        if (index >= 0) {
            s->r165[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r168: two Thumb store words (sorted absolute-address key table). */
    {
        int index = cp_htp_r168_index(offset);
        if (index >= 0) {
            s->r168[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r166: single Thumb BFI RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r166_index(offset);
        if (index >= 0) {
            s->r166[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r169: single Thumb BIC RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r169_index(offset);
        if (index >= 0) {
            s->r169[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r170: single Thumb BIC RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r170_index(offset);
        if (index >= 0) {
            s->r170[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r171: single Thumb ORR RMW word (sorted absolute-address key table). */
    {
        int index = cp_htp_r171_index(offset);
        if (index >= 0) {
            s->r171[index] = value;
            return CP_HTP_OK;
        }
    }
    /* r134: remaining TBH configuration words (sorted key table). */
    {
        int index = cp_htp_r134_index(offset);
        if (index >= 0) {
            s->r134[index] = value;
            return CP_HTP_OK;
        }
    }
    if (offset == CP_HTP_STROBE0000_OFFSET) {
        if (value & ~CP_HTP_STROBE0000_MASK) {
            return CP_HTP_ERR_ACCESS;
        }
        s->strobe0000 = value;
        return CP_HTP_OK;
    }
    return CP_HTP_ERR_ACCESS;
}
