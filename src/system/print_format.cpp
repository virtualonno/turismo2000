#include "print_format.h"

namespace pdistd {

PrintFormatTargetBase::PrintFormatTargetBase()
{
}

PrintFormatTargetBase::~PrintFormatTargetBase()
{
}

int PrintFormatTargetBase::put(int)
{
    return 0;
}

}

/* Entry i is 10^(i - 324), as the bits of a double. The values start from 1.0
   and go up by multiplying by ten and down by dividing by ten, so most of them
   carry the rounding of every step. The last seven entries are unused.
   64-byte alignment also preserves the retail .rodata section alignment (0x40). */
extern const unsigned long kPowerOfTenBits[640] __attribute__((aligned(64))) = {
    0x0000000000000000, 0x0000000000000002, 0x0000000000000014, 0x00000000000000ca, 0x00000000000007e8,
    0x0000000000004f10, 0x00000000000316a2, 0x00000000001ee256, 0x000000000134d761, 0x000000000c1069cd,
    0x0000000078a42205, 0x00000004b6695433, 0x0000002f201d49fb, 0x000001d74124e3d1, 0x000012688b70e62b,
    0x0000b8157268fdaf, 0x000730d67819e8d6, 0x0031fa182c40c618, 0x0066789e3750f79e, 0x009c16c5c5253586,
    0x00d18e3b9b374174, 0x0105f1ca820511d1, 0x013b6e3d22865645, 0x017124e63593f5eb, 0x01a56e1fc2f8f366,
    0x01dac9a7b3b73040, 0x0210be08d0527e28, 0x0244ed8b04671db2, 0x027a28edc580e51e, 0x02b059949b708f33,
    0x02e46ff9c24cb300, 0x03198bf832dfdfc0, 0x034feef63f97d7b0, 0x0383f559e7bee6ce, 0x03b8f2b061aea082,
    0x03ef2f5c7a1a48a2, 0x04237d99cc506d65, 0x04585d003f6488be, 0x048e74404f3daaed, 0x04c308a831868ad4,
    0x04f7cad23de82d89, 0x052dbd86cd6238eb, 0x05629674405d6393, 0x05973c115074bc78, 0x05cd0b15a491eb96,
    0x060226ed86db333e, 0x0636b0a8e892000d, 0x066c5cd322b68010, 0x06a1ba03f5b2100a, 0x06d62884f31e940d,
    0x070bb2a62fe63910, 0x07414fa7ddefe3aa, 0x0775a391d56bdc95, 0x07ab0c764ac6d3ba, 0x07e0e7c9eebc4454,
    0x081521bc6a6b5569, 0x084a6a2b85062ac3, 0x0880825b3323daba, 0x08b4a2f1ffecd169, 0x08e9cbae7fe805c3,
    0x09201f4d0ff1039a, 0x0954272053ed4480, 0x098930e868e895a0, 0x09bf7d228322bb08, 0x09f3ae3591f5b4e5,
    0x0a2899c2f673221e, 0x0a5ec033b40feaa5, 0x0a9338205089f2a7, 0x0ac8062864ac6f51, 0x0afe07b27dd78b25,
    0x0b32c4cf8ea6b6f7, 0x0b677603725064b5, 0x0b9d53844ee47de2, 0x0bd25432b14ecead, 0x0c06e93f5da28258,
    0x0c3ca38f350b22ee, 0x0c71e6398126f5d5, 0x0ca65fc7e170b34a, 0x0cdbf7b9d9cce01d, 0x0d117ad428200c12,
    0x0d45d98932280f16, 0x0d7b4feb7eb212db, 0x0db111f32f2f4bc9, 0x0de5566ffafb1ebb, 0x0e1aac0bf9b9e66a,
    0x0e50ab877c143002, 0x0e84d6695b193c02, 0x0eba0c03b1df8b03, 0x0ef047824f2bb6e2, 0x0f245962e2f6a49a,
    0x0f596fbb9bb44dc0, 0x0f8fcbaa82a16130, 0x0fc3df4a91a4dcbe, 0x0ff8d71d360e13ed, 0x102f0ce4839198e8,
    0x1063680ed23aff91, 0x1098421286c9bf75, 0x10ce5297287c2f52, 0x1102f39e794d9d93, 0x1137b08617a104f8,
    0x116d9ca79d894636, 0x11a281e8c275cbe2, 0x11d72262f3133eda, 0x120ceafbafd80e90, 0x124212dd4de7091a,
    0x12769794a160cb60, 0x12ac3d79c9b8fe38, 0x12e1a66c1e139ee3, 0x131610072598869c, 0x134b9408eefea843,
    0x13813c85955f292a, 0x13b58ba6fab6f375, 0x13eaee90b964b052, 0x1420d51a73deee33, 0x14550a6110d6a9c0,
    0x148a4cf9550c5430, 0x14c0701bd527b49e, 0x14f48c22ca71a1c5, 0x1529af2b7d0e0a36, 0x15600d7b2e28c662,
    0x159410d9f9b2f7fa, 0x15c91510781fb5f8, 0x15ff5a549627a376, 0x16339874ddd8c62a, 0x16687e92154ef7b5,
    0x169e9e369aa2b5a2, 0x16d322e220a5b185, 0x1707eb9aa8cf1de6, 0x173de6815302e560, 0x1772b010d3e1cf5c,
    0x17a75c1508da4333, 0x17dd331a4b10d400, 0x18123ff06eea8480, 0x1846cfec8aa525a0, 0x187c83e7ad4e6f08,
    0x18b1d270cc510565, 0x18e6470cff6546be, 0x191bd8d03f3e986d, 0x1951678227871f44, 0x1985c162b168e715,
    0x19bb31bb5dc320da, 0x19f0ff151a99f488, 0x1a253eda614071aa, 0x1a5a8e90f9908e15, 0x1a90991a9bfa58cd,
    0x1ac4bf6142f8ef00, 0x1af9ef3993b72ac0, 0x1b303583fc527ab8, 0x1b6442e4fb671966, 0x1b99539e3a40dfc0,
    0x1bcfa885c8d117b0, 0x1c03c9539d82aece, 0x1c38bba884e35a82, 0x1c6eea92a61c3122, 0x1ca3529ba7d19eb5,
    0x1cd8274291c60662, 0x1d0e3113363787fa, 0x1d42deac01e2b4fc, 0x1d779657025b623b, 0x1dad7becc2f23aca,
    0x1de26d73f9d764be, 0x1e1708d0f84d3dee, 0x1e4ccb0536608d6a, 0x1e81fee341fc5862, 0x1eb67e9c127b6e7b,
    0x1eec1e43171a4a1a, 0x1f2192e9ee706e50, 0x1f55f7a46a0c89e4, 0x1f8b758d848fac5d, 0x1fc1297872d9cbba,
    0x1ff573d68f903ea9, 0x202ad0cc33744e53, 0x2060c27fa028b0f4, 0x2094f31f8832dd31, 0x20ca2fe76a3f947d,
    0x21005df0a267bcce, 0x2134756ccb01ac02, 0x216992c7fdc21702, 0x219ff779fd329cc2, 0x21d3faac3e3fa1f9,
    0x2208f9574dcf8a77, 0x223f37ad21436d15, 0x227382cc34ca242d, 0x22a8637f41fcad38, 0x22de7c5f127bd886,
    0x23130dbb6b8d6754, 0x2347d12a4670c129, 0x237dc574d80cf173, 0x23b29b69070816e8, 0x23e7424348ca1ca2,
    0x241d12d41afca3ca, 0x24522bc490dde65e, 0x2486b6b5b5155ff6, 0x24bc6463225ab7f3, 0x24f1bebdf578b2f8,
    0x25262e6d72d6dfb6, 0x255bba08cf8c97a3, 0x2591544581b7dec6, 0x25c5a956e225d678, 0x25fb13ac9aaf4c16,
    0x2630ec4be0ad8f8e, 0x2665275ed8d8f371, 0x269a71368f0f304d, 0x26d086c219697e30, 0x2704a8729fc3ddbc,
    0x2739d28f47b4d52b, 0x277023998cd1053b, 0x27a42c7ff005468a, 0x27d9379fec06982d, 0x280f8587e7083e38,
    0x2843b374f06526e3, 0x2878a0522c7e709c, 0x28aec866b79e0cc3, 0x28e33d4032c2c7fa, 0x29180c903f7379f8,
    0x294e0fb44f505876, 0x2982c9d0b192374a, 0x29b77c44ddf6c51c, 0x29ed5b5615747663, 0x2a225915cd68c9fe,
    0x2a56ef5b40c2fc7e, 0x2a8cab3210f3bb9d, 0x2ac1eaff4a985542, 0x2af665bf1d3e6a92, 0x2b2bff2ee48e0536,
    0x2b617f7d4ed8c342, 0x2b95df5ca28ef412, 0x2bcb5733cb32b116, 0x2c0116805effaeae, 0x2c355c2076bf9a5a,
    0x2c6ab328946f80f0, 0x2ca0aff95cc5b096, 0x2cd4dbf7b3f71cbb, 0x2d0a12f5a0f4e3ea, 0x2d404bd984990e72,
    0x2d745ecfe5bf520e, 0x2da97683df2f2692, 0x2ddfd424d6faf036, 0x2e13e497065cd622, 0x2e48ddbcc7f40baa,
    0x2e7f152bf9f10e95, 0x2eb36d3b7c36a91d, 0x2ee8488a5b445364, 0x2f1e5aacf215683d, 0x2f52f8ac174d6126,
    0x2f87b6d71d20b96f, 0x2fbda48ce468e7cb, 0x2ff286d80ec190df, 0x3027288e1271f517, 0x305cf2b1970e725d,
    0x309217aefe69077a, 0x30c69d9abe034958, 0x30fc45016d841bae, 0x3131ab20e472914d, 0x316615e91d8f35a0,
    0x319b9b6364f30308, 0x31d1411e1f17e1e5, 0x32059165a6ddda5e, 0x323af5bf109550f6, 0x3270d9976a5d529a,
    0x32a50ffd44f4a740, 0x32da53fc9631d110, 0x3310747ddddf22aa, 0x3344919d5556eb55, 0x3379b604aaaca62a,
    0x33b011c2eaabe7da, 0x33e41633a556e1d0, 0x34191bc08eac9a44, 0x344f62b0b257c0d5, 0x34839dae6f76d885,
    0x34b8851a0b548ea6, 0x34eea6608e29b250, 0x352327fc58da0f72, 0x3557f1fb6f10934e, 0x358dee7a4ad4b822,
    0x35c2b50c6ec4f315, 0x35f7624f8a762fda, 0x362d3ae36d13bbd0, 0x366244ce242c5562, 0x3696d601ad376abb,
    0x36cc8b821885456a, 0x3701d7314f534b62, 0x37364cfda3281e3b, 0x376be03d0bf225ca, 0x37a16c262777579e,
    0x37d5c72fb1552d86, 0x380b38fb9daa78e8, 0x3841039d428a8b91, 0x38754484932d2e75, 0x38aa95a5b7f87a12,
    0x38e09d8792fb4c4b, 0x3914c4e977ba1f5e, 0x3949f623d5a8a735, 0x398039d665896881, 0x39b4484bfeebc2a1,
    0x39e95a5efea6b349, 0x3a1fb0f6be50601b, 0x3a53ce9a36f23c11, 0x3a88c240c4aecb15, 0x3abef2d0f5da7dda,
    0x3af357c299a88ea8, 0x3b282db34012b252, 0x3b5e392010175ee6, 0x3b92e3b40a0e9b50, 0x3bc79ca10c924224,
    0x3bfd83c94fb6d2ad, 0x3c32725dd1d243ac, 0x3c670ef54646d497, 0x3c9cd2b297d889bd, 0x3cd203af9ee75616,
    0x3d06849b86a12b9c, 0x3d3c25c268497683, 0x3d719799812dea12, 0x3da5fd7fe1796497, 0x3ddb7cdfd9d7bdbd,
    0x3e112e0be826d696, 0x3e45798ee2308c3b, 0x3e7ad7f29abcaf4a, 0x3eb0c6f7a0b5ed8e, 0x3ee4f8b588e368f1,
    0x3f1a36e2eb1c432d, 0x3f50624dd2f1a9fc, 0x3f847ae147ae147b, 0x3fb999999999999a, 0x3ff0000000000000,
    0x4024000000000000, 0x4059000000000000, 0x408f400000000000, 0x40c3880000000000, 0x40f86a0000000000,
    0x412e848000000000, 0x416312d000000000, 0x4197d78400000000, 0x41cdcd6500000000, 0x4202a05f20000000,
    0x42374876e8000000, 0x426d1a94a2000000, 0x42a2309ce5400000, 0x42d6bcc41e900000, 0x430c6bf526340000,
    0x4341c37937e08000, 0x4376345785d8a000, 0x43abc16d674ec800, 0x43e158e460913d00, 0x4415af1d78b58c40,
    0x444b1ae4d6e2ef50, 0x4480f0cf064dd592, 0x44b52d02c7e14af6, 0x44ea784379d99db4, 0x45208b2a2c280290,
    0x4554adf4b7320334, 0x4589d971e4fe8401, 0x45c027e72f1f1281, 0x45f431e0fae6d721, 0x46293e5939a08ce9,
    0x465f8def8808b023, 0x4693b8b5b5056e16, 0x46c8a6e32246c99c, 0x46fed09bead87c03, 0x4733426172c74d82,
    0x476812f9cf7920e2, 0x479e17b84357691a, 0x47d2ced32a16a1b0, 0x48078287f49c4a1c, 0x483d6329f1c35ca3,
    0x48725dfa371a19e6, 0x48a6f578c4e0a060, 0x48dcb2d6f618c878, 0x4911efc659cf7d4b, 0x49466bb7f0435c9e,
    0x497c06a5ec5433c6, 0x49b18427b3b4a05c, 0x49e5e531a0a1c873, 0x4a1b5e7e08ca3a90, 0x4a511b0ec57e649a,
    0x4a8561d276ddfdc0, 0x4ababa4714957d30, 0x4af0b46c6cdd6e3e, 0x4b24e1878814c9ce, 0x4b5a19e96a19fc42,
    0x4b905031e2503da9, 0x4bc4643e5ae44d13, 0x4bf97d4df19d6058, 0x4c2fdca16e04b86e, 0x4c63e9e4e4c2f345,
    0x4c98e45e1df3b016, 0x4ccf1d75a5709c1c, 0x4d03726987666192, 0x4d384f03e93ff9f6, 0x4d6e62c4e38ff874,
    0x4da2fdbb0e39fb48, 0x4dd7bd29d1c87a1a, 0x4e0dac74463a98a0, 0x4e428bc8abe49f64, 0x4e772ebad6ddc73d,
    0x4eacfa698c95390c, 0x4ee21c81f7dd43a8, 0x4f16a3a275d49492, 0x4f4c4c8b1349b9b6, 0x4f81afd6ec0e1412,
    0x4fb61bcca7119916, 0x4feba2bfd0d5ff5c, 0x502145b7e285bf9a, 0x50559725db272f80, 0x508afcef51f0fb60,
    0x50c0de1593369d1c, 0x50f5159af8044463, 0x512a5b01b605557c, 0x516078e111c3556e, 0x5194971956342aca,
    0x51c9bcdfabc1357c, 0x5200160bcb58c16e, 0x52341b8ebe2ef1ca, 0x526922726dbaae3c, 0x529f6b0f092959cb,
    0x52d3a2e965b9d81f, 0x53088ba3bf284e27, 0x533eae8caef261b1, 0x53732d17ed577d0f, 0x53a7f85de8ad5c53,
    0x53ddf67562d8b368, 0x5412ba095dc77021, 0x5447688bb5394c29, 0x547d42aea2879f33, 0x54b249ad2594c380,
    0x54e6dc186ef9f460, 0x551c931e8ab87178, 0x5551dbf316b346eb, 0x558652efdc6018a6, 0x55bbe7abd3781ed0,
    0x55f170cb642b1342, 0x5625ccfe3d35d812, 0x565b403dcc834e16, 0x569108269fd210ce, 0x56c54a3047c69502,
    0x56fa9cbc59b83a42, 0x5730a1f5b8132469, 0x5764ca732617ed83, 0x5799fd0fef9de8e4, 0x57d03e29f5c2b18e,
    0x58044db473335df2, 0x583961219000356e, 0x586fb969f40042ca, 0x58a3d3e2388029be, 0x58d8c8dac6a0342e,
    0x590efb117848413a, 0x59435ceaeb2d28c4, 0x59783425a5f872f5, 0x59ae412f0f768fb2, 0x59e2e8bd69aa19cf,
    0x5a17a2ecc414a043, 0x5a4d8ba7f519c854, 0x5a827748f9301d34, 0x5ab7151b377c2481, 0x5aecda62055b2da1,
    0x5b22087d4358fc85, 0x5b568a9c942f3ba6, 0x5b8c2d43b93b0a90, 0x5bc19c4a53c4e69a, 0x5bf6035ce8b62040,
    0x5c2b843422e3a850, 0x5c6132a095ce4932, 0x5c957f48bb41db7e, 0x5ccadf1aea12525e, 0x5d00cb70d24b737b,
    0x5d34fe4d06de505a, 0x5d6a3de04895e470, 0x5da066ac2d5daec6, 0x5dd4805738b51a78, 0x5e09a06d06e26116,
    0x5e400444244d7cae, 0x5e7405552d60dbda, 0x5ea906aa78b912d0, 0x5edf485516e75784, 0x5f138d352e5096b2,
    0x5f48708279e4bc5e, 0x5f7e8ca3185deb76, 0x5fb317e5ef3ab32a, 0x5fe7dddf6b095ff4, 0x601dd55745cbb7f1,
    0x6052a5568b9f52f7, 0x60874eac2e8727b5, 0x60bd22573a28f1a2, 0x60f2357684599705, 0x6126c2d4256ffcc6,
    0x615c73892ecbfbf8, 0x6191c835bd3f7d7b, 0x61c63a432c8f5cda, 0x61fbc8d3f7b33410, 0x62315d847ad0008a,
    0x6265b4e5998400ac, 0x629b221effe500d7, 0x62d0f5535fef2086, 0x630532a837eae8a8, 0x633a7f5245e5a2d2,
    0x63708f936baf85c3, 0x63a4b378469b6734, 0x63d9e05658424101, 0x64102c35f72968a1, 0x6444374374f3c2c9,
    0x647945145230b37b, 0x64af965966bce05a, 0x64e3bdf7e0360c38, 0x6518ad75d8438f46, 0x654ed8d34e547318,
    0x6583478410f4c7ef, 0x65b819651531f9eb, 0x65ee1fbe5a7e7866, 0x6622d3d6f88f0b40, 0x665788ccb6b2ce10,
    0x668d6affe45f8194, 0x66c262dfeebbb0fc, 0x66f6fb97ea6a9d3b, 0x672cba7de505448a, 0x6761f48eaf234ad6,
    0x679671b25aec1d8c, 0x67cc0e1ef1a724ef, 0x680188d357087715, 0x6835eb082cca94da, 0x686b65ca37fd3a10,
    0x68a11f9e62fe444a, 0x68d56785fbbdd55c, 0x690ac1677aad4ab3, 0x6940b8e0acac4eb0, 0x6974e718d7d7625c,
    0x69aa20df0dcd3af3, 0x69e0548b68a044d8, 0x6a1469ae42c8560e, 0x6a498419d37a6b92, 0x6a7fe52048590676,
    0x6ab3ef342d37a40a, 0x6ae8eb0138858d0c, 0x6b1f25c186a6f04f, 0x6b537798f4285631, 0x6b88557f31326bbd,
    0x6bbe6adefd7f06ac, 0x6bf302cb5e6f642c, 0x6c27c37e360b3d37, 0x6c5db45dc38e0c85, 0x6c9290ba9a38c7d3,
    0x6cc734e940c6f9c8, 0x6cfd022390f8b83a, 0x6d3221563a9b7324, 0x6d66a9abc9424fed, 0x6d9c5416bb92e3e8,
    0x6dd1b48e353bce71, 0x6e0621b1c28ac20d, 0x6e3baa1e332d7290, 0x6e714a52dffc679a, 0x6ea59ce797fb8180,
    0x6edb04217dfa61e0, 0x6f10e294eebc7d2c, 0x6f451b3a2a6b9c77, 0x6f7a6208b5068395, 0x6fb07d457124123d,
    0x6fe49c96cd6d16cc, 0x7019c3bc80c85c7f, 0x70501a55d07d39cf, 0x708420eb449c8843, 0x70b9292615c3aa54,
    0x70ef736f9b3494e9, 0x7123a825c100dd12, 0x7158922f31411456, 0x718eb6bafd91596c, 0x71c33234de7ad7e4,
    0x71f7fec216198ddd, 0x722dfe729b9ff154, 0x7262bf07a143f6d4, 0x72976ec98994f489, 0x72cd4a7bebfa31ab,
    0x73024e8d737c5f0b, 0x7336e230d05b76ce, 0x736c9abd04725482, 0x73a1e0b622c774d1, 0x73d658e3ab795205,
    0x740bef1c9657a686, 0x74417571ddf6c814, 0x7475d2ce55747a19, 0x74ab4781ead1989f, 0x74e10cb132c2ff63,
    0x75154fdd7f73bf3c, 0x754aa3d4df50af0b, 0x7580a6650b926d67, 0x75b4cffe4e7708c1, 0x75ea03fde214caf1,
    0x7620427ead4cfed7, 0x7654531e58a03e8d, 0x768967e5eec84e30, 0x76bfc1df6a7a61bc, 0x76f3d92ba28c7d16,
    0x7728cf768b2f9c5c, 0x775f03542dfb8373, 0x779362149cbd3228, 0x77c83a99c3ec7eb2, 0x77fe494034e79e5e,
    0x7832edc82110c2fb, 0x7867a93a2954f3ba, 0x789d9388b3aa30a8, 0x78d27c35704a5e69, 0x79071b42cc5cf603,
    0x793ce2137f743384, 0x79720d4c2fa8a032, 0x79a6909f3b92c83e, 0x79dc34c70a777a4e, 0x7a11a0fc668aac71,
    0x7a46093b802d578d, 0x7a7b8b8a6038ad70, 0x7ab137367c236c66, 0x7ae585041b2c4780, 0x7b1ae64521f75960,
    0x7b50cfeb353a97dc, 0x7b8503e602893dd3, 0x7bba44df832b8d48, 0x7bf06b0bb1fb384d, 0x7c2485ce9e7a0660,
    0x7c59a742461887f8, 0x7c9008896bcf54fb, 0x7cc40aabc6c32a3a, 0x7cf90d56b873f4c8, 0x7d2f50ac6690f1fa,
    0x7d63926bc01a973c, 0x7d987706b0213d0b, 0x7dce94c85c298c4e, 0x7e031cfd3999f7b1, 0x7e37e43c8800759d,
    0x7e6ddd4baa009304, 0x7ea2aa4f4a405be2, 0x7ed754e31cd072da, 0x7f0d2a1be4048f90, 0x7f423a516e82d9ba,
    0x7f76c8e5ca239028, 0x7fac7b1f3cac7432, 0x7fe1ccf385ebc89f,
};

extern const unsigned long kPowersOfTen[20] = {
    1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000,
    10000000000, 100000000000, 1000000000000, 10000000000000, 100000000000000,
    1000000000000000, 10000000000000000, 100000000000000000, 1000000000000000000,
};

extern const char kDigits[32] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
};

struct Parse {
    static int length(const char *text) {
        const char *end = text;
        while (*end)
            ++end;
        return end - text;
    }
    static int number(const char *s, const char **end) {
        int value = 0;
        int digit;
        while ((digit = (*s - '0') & 255) < 10) {
            ++s;
            value = value * 10 + digit;
        }
        *end = s;
        return value;
    }
};

template <class T>
static inline T nextFormatArg(char *&args)
{
    args += 8;
    T *slot = (T *)(args - 8);
    return *slot;
}

namespace pdistd {
/* Formats an argument list, giving each character to the target. */
extern "C" int formatToTarget(PrintFormatTargetBase *target, const char *format, void *arguments)
{
    char *args = (char *)arguments;
    enum { LEFT = 1, PLUS = 2, ZERO = 4, SPACE = 8, ALT = 16, GENERAL = 64 };
    enum { NORMAL, SHORT, LONG, LONG_LONG };
    enum { OCT, DEC, HEX };
    char buffer[634];
    int count = 0;
    int ch, next;
#define PUT(c) \
    { \
        if (target->put(c) == -1) \
            return -1; \
        ++count; \
    }
    for (;;) {
        ch = format[0];
        next = format[1];
        ++format;
        if (!ch)
            break;
        if (ch != '%') {
            PUT(ch);
            continue;
        }
        if (next == '%') {
            PUT('%');
            ++format;
            continue;
        }
        const char *start = format;
        int flags = 0, width = 0, precision = -1, size = NORMAL;
        for (; ; ++format) {
            ch = *format;
            switch (ch) {
            case '-':
                flags |= LEFT;
                continue;
            case '+':
                flags |= PLUS;
                continue;
            case '0':
                flags |= ZERO;
                continue;
            case ' ':
                flags |= SPACE;
                continue;
            case '#':
                flags |= ALT;
                continue;
            }
            if (ch >= '0' && ch <= '9') {
                width = Parse::number(format, &format);
                ch = *format;
            } else if (ch == '*') {
                width = nextFormatArg<int>(args);
                if (width < 0) {
                    width = -width;
                    flags |= PLUS;      /* the C library sets LEFT */
                }
                ch = *++format;
            }
            break;
        }
        if (ch == '.') {
            ch = *++format;
            if (ch >= '0' && ch <= '9')
                precision = Parse::number(format, &format);
            else if (ch == '*') {
                precision = nextFormatArg<int>(args);
                ++format;
            }
            if (precision < 0)
                precision = 0;
            ch = *format;
        }
        if (ch == 'L') {
            size = LONG_LONG;
            ch = *++format;
        } else if (ch == 'h') {
            size = SHORT;
            ch = *++format;
        } else if (ch == 'l') {
            size = LONG;
            ch = *++format;
            if (ch == 'l') {
                size = LONG_LONG;
                ch = *++format;
            }
        }
        ++format;
        int sign = 0, prefix = 0;       /* the lowest byte of prefix is its length */
        int fixed = 0;
        int radix, length, spaces, zeroes, exponent, tail, signLen, prefixLen;
        char *text;
        int expChar;
        long n;
        unsigned long value;
        int pad, total, digit;
        char *end, *p;
        switch (ch) {
        case 'c':
            PUT((char)nextFormatArg<int>(args));
            break;
        case 's': {
            text = nextFormatArg<char *>(args);
            end = text;
            length = Parse::length(end);
            if (precision >= 0 && length > precision)
                length = precision;
            spaces = 0;
            signLen = 0;
            prefixLen = 0;
            zeroes = 0;
            tail = 0;
            goto output;
        }
        case 'o':
            if (flags & ALT)
                prefix = ('0' << 8) | 1;
            radix = OCT;
            goto integer;
        case 'p':
            ch = 'x';
            size = NORMAL;
            flags |= ALT;
        case 'x': case 'X':
            if (flags & ALT)
                prefix = (ch << 16) | ('0' << 8) | 2;
            radix = HEX;
            goto integer;
        case 't':
            /* Insert a decimal point in the signed integer digits. */
            fixed = 1;
        case 'd': case 'i':
            sign = -1;
        case 'u':
            radix = DEC;
        integer: {
            if (size == NORMAL) {
                n = nextFormatArg<int>(args);
                value = n & 0xffffffffUL;
            } else if (size == LONG || size == LONG_LONG) {
                n = nextFormatArg<long>(args);
                value = n;
            } else if (size == SHORT) {
                n = nextFormatArg<short>(args);
                value = n & 0xffff;
            } else {
                n = 0;
                value = 0;
            }
            if (sign < 0) {
                sign = (flags & SPACE) ? ' ' : 0;
                if (flags & PLUS)
                    sign = '+';
                if (n < 0) {
                    value = -n;
                    sign = '-';
                }
            }
            length = 0;
            const char *digits;
            int mask;
            switch (radix) {
            case OCT:
                digits = kDigits;
                mask = 7;
                pad = 3;
                goto convert;
            case HEX:
                digits = ch == 'X' ? kDigits + 16 : kDigits;
                mask = 15;
                pad = 4;
            convert: {
                end = buffer + sizeof(buffer);
                p = end - 1;
                do {
                    *p-- = digits[(int)value & mask];
                    value >>= pad;
                } while (value);
                /* p is one byte before the first digit, so this counts one too
                   many and whatever the buffer held there comes out first. */
                length = end - p;
                break;
            }
            case DEC: {
                end = buffer + sizeof(buffer);
                pad = 1;
                while (pad < 19 && value >= kPowersOfTen[pad])
                    ++pad;
                length = pad;
                char *point = 0;
                if (fixed) {
                    length = 0;
                    point = end - precision - 1;
                    if (pad < precision)
                        length = precision;
                    else
                        length = pad;
                    ++length;
                    precision = -1;
                }
                p = end - length;
                pad = length - fixed;
                for (--pad; pad >= 0; --pad) {
                    unsigned long power = kPowersOfTen[pad];
                    digit = 0;
                    while (value >= power) {
                        value -= power;
                        ++digit;
                    }
                    if (p == point)
                        *p++ = '.';
                    *p++ = '0' + digit;
                }
                break;
            }
            }
            text = buffer + sizeof(buffer) - length;
            zeroes = length < precision ? precision - length : 0;
            tail = 0;
            prefixLen = prefix & 255;
            spaces = 0;
            signLen = 0;
            if (sign)
                ++signLen;
        }
        output: {
            total = (signLen + zeroes) + (length + prefixLen);
            if (total < width) {
                pad = width - total;
                if (flags & ZERO)
                    zeroes += pad;
                else if (flags & LEFT)
                    tail += pad;
                else
                    spaces += pad;
            }
            const char *cursor = text;
            while (spaces > 0) {
                PUT(' ');
                --spaces;
            }
            if (sign)
                PUT(sign);
            pad = 0;
            while (pad++ < prefixLen)
                PUT(prefix >> (pad << 3));
            while (zeroes > 0) {
                PUT('0');
                --zeroes;
            }
            while (length > 0) {
                PUT(*cursor++);
                --length;
            }
            while (tail > 0) {
                PUT(' ');
                --tail;
            }
            break;
        }
        case 'e': case 'E':
            expChar = ch;
            goto defaultPrecision;
        case 'f': case 'F':
            expChar = 0;
        defaultPrecision:
            if (precision < 0)
                precision = 6;
            goto floating;
        case 'g': case 'G':
            if (precision < 1)
                precision = 1;
            flags |= GENERAL;
            expChar = -1;
        floating: {
            int power;
            if (ch != 'F') {
                value = nextFormatArg<unsigned long>(args);
                n = value;
            } else {
                /* %F takes a float's bits from an int slot and widens them to a
                   double's bits. The shift lines up the fraction and exponent,
                   and 0x380 is the difference between the exponent biases. A
                   negative float's sign fills bits 60 to 63; adding 0xc80 instead
                   leaves only bit 63. The zero test reads bits 21 to 30, not the
                   exponent's 23 to 30, so the larger subnormals pass it and come
                   out with a wrong value. docs/assembly.md says why this block is
                   inferred to be hand-written. */
                long signMask, bias, fraction, negativeBias, nonzero;
                n = nextFormatArg<int>(args);
                __asm__ ("li      %2, 0x380\n\t"
                         "li      %4, 0xc80\n\t"
                         "dsll32  %2, %2, 20\n\t"
                         "dsll32  %4, %4, 20\n\t"
                         "sra     %1, %0, 31\n\t"
                         "dsll    %3, %0, 29\n\t"
                         "movn    %2, %4, %1\n\t"
                         "lui     %5, 0x7fe0\n\t"
                         "daddu   %3, %3, %2\n\t"
                         "and     %5, %0, %5\n\t"
                         "move    %0, $0\n\t"
                         "movn    %0, %3, %5"
                         : "+r"(n), "=&r"(signMask), "=&r"(bias), "=&r"(fraction),
                           "=&r"(negativeBias), "=&r"(nonzero));
                value = n;
            }
            sign = (flags & SPACE) ? ' ' : 0;
            if (flags & PLUS)
                sign = '+';
            if (n < 0) {
                value = (unsigned long)n << 1;
                value >>= 1;
                sign = '-';
            }
            exponent = 0;
            int places = precision + 1;
            if (value) {
                int low = 0, high = 633;
                int mid = (low + high) >> 1;
                unsigned long power = kPowerOfTenBits[mid];
                while (value != power && low != mid) {
                    if (value < power)
                        high = mid;
                    else
                        low = mid;
                    mid = (low + high) >> 1;
                    power = kPowerOfTenBits[mid];
                }
                exponent = mid - 324;
            }
            if (expChar < 0) {
                expChar = ch - 2;
                if (exponent >= -4 && exponent < precision)
                    expChar = 0;
            }
            int point;
            if (!expChar) {
                ch = exponent + places;
                point = exponent + 1;
            } else {
                ch = places;
                point = 1;
            }
            total = exponent + 324;
            if (ch > total)
                ch = total;
            const unsigned long implicit = 1UL << 52;
            int scale = (value >> 52) & 2047;
            unsigned long bits = value & (implicit - 1);
            if (scale)
                bits |= implicit;
            unsigned long fraction = bits;
            int significant = 0;
            pad = 0;
            while (ch > 0) {
                --ch;
                unsigned long powerBits = kPowerOfTenBits[total];
                digit = 0;
                power = (powerBits >> 52) & 2047;
                powerBits &= implicit - 1;
                bits = powerBits | implicit;
                if (!power)
                    bits = powerBits;
                length = scale - power;
                if (length >= 0) {
                    fraction <<= length;
                    scale -= length;
                    while (fraction >= bits) {
                        fraction -= bits;
                        ++digit;
                    }
                    if (fraction) {
                        while (fraction < implicit) {
                            fraction <<= 1;
                            --scale;
                        }
                    }
                }
                if (pad == point) {
                    significant = pad;
                    buffer[pad++] = '.';
                }
                buffer[pad++] = '0' + digit;
                if (digit)
                    significant = pad;
                --total;
            }
            spaces = 0;
            signLen = 0;
            if (sign)
                ++signLen;
            zeroes = 0;
            int trailing, expLen;
            if (!expChar) {
                int places = precision + 2;
                ch = exponent + places;
                expLen = 0;
                trailing = ch - significant;
            } else {
                trailing = 0;
                if (!(flags & GENERAL)) {
                    ch = precision + 2;
                    trailing = ch - significant;
                }
                else if ((flags & ALT) && significant == 1)
                    ++significant;
                expLen = 4;
                if (exponent < -99 || exponent > 99)
                    expLen = 5;
            }
            total = (signLen + trailing) + (expLen + significant);
            tail = 0;
            if (total < width) {
                pad = width - total;
                if (flags & ZERO)
                    zeroes += pad;
                else if (flags & LEFT)
                    tail += pad;
                else
                    spaces += pad;
            }
            while (spaces > 0) {
                PUT(' ');
                --spaces;
            }
            if (sign)
                PUT(sign);
            while (zeroes > 0) {
                PUT('0');
                --zeroes;
            }
            text = buffer;
            while (significant > 0) {
                PUT(*text++);
                --significant;
            }
            while (trailing > 0) {
                PUT('0');
                --trailing;
            }
            if (expChar) {
                if (target->put(expChar) == -1)
                    return -1;
                /* The count includes the exponent sign, but it isn't sent to put. */
                length = exponent;
                sign = '+';
                if (length < 0) {
                    sign = '-';
                    length = -length;
                }
                digit = length / 100;
                length %= 100;
                if (digit)
                    PUT('0' + digit);
                digit = length / 10;
                length %= 10;
                if (target->put('0' + digit) == -1)
                    return -1;
                if (target->put('0' + length) == -1)
                    return -1;
                count += 4;
            }
            while (tail > 0) {
                PUT(' ');
                --tail;
            }
            break;
        }
        default:
            format = start;
            break;
        }
    }
#undef PUT
    return count;
}

}
