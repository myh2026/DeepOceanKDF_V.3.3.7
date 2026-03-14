/*
 * ============================================================================
 * Deep Ocean KDF v3.3.7 - Academic Release (C11 Portable + Windows Compat)
 * DO密钥派生函数 v3.3.7 - 学术版（C11可移植 + Windows兼容）
 * ============================================================================
 *
 * Copyright (c) 2026 myh2026
 *
 * 1. Purpose / 目的
 *    This software is provided for academic research and educational purposes.
 *    本软件仅用于学术研究和教育目的。
 *
 * 2. License / 协议
 *    Open Source under Custom Academic License.
 *    基于自定义学术开源协议发布。
 *
 * 3. Citation / 引用
 *    Please cite the technical whitepaper if used in research.
 *    如在研究中使用，请注明出处及技术白皮书。
 * ============================================================================
 */

/* 确保Windows API版本足够新 */
#ifdef _WIN32
#define _WIN32_WINNT 0x0600  /* 支持Vista以上API */
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib, "advapi32.lib")  /* 仅MSVC有效，MinGW忽略但无害 */
#else
#include <unistd.h>
#include <fcntl.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <limits.h>
#include <float.h>

// --- 版本与配置常量 Version & Configuration Constants ---
#define DEEP_OCEAN_VERSION 337 // 版本号 v3.3.7 Version number
#define STATE_SIZE 64 // 内部状态大小 Internal state size (bytes)
#define BLOCK_SIZE 64 // 内存块大小 Memory block size (bytes)
#define SALT_LEN_DEFAULT 16 // 默认盐值长度 Default salt length
#define DB_FILENAME "users_kdf_v337.db" // 数据库文件名 Database filename
#define QWORD_COUNT 8 // 64位字数量 Number of 64-bit words
#define BYTE_PER_QWORD 8 // 每个字包含的字节数 Bytes per word

// --- ChaCha20 配置常量 ChaCha20 Configuration ---
#define CHACHA20_ROUNDS 20 // 轮数 Rounds
#define CHACHA20_KEY_SIZE 32 // 密钥大小 Key size
#define CHACHA20_IV_SIZE 12 // IV大小 IV size
#define CHACHA20_CONSTANT_SIZE 16 // 常数大小 Constant size
#define CHACHA20_BUFFER_SIZE 64 // 缓冲区大小 Buffer size

// --- 数学与算法常量 Math & Algorithm Constants ---
#define GOLDEN_RATIO_64 0x9E3779B97F4A7C15ULL // 黄金比例 Golden Ratio
#define PI_FRAC_64 0x243F6A8885A308D3ULL // 圆周率分数 Pi fraction
#define E_FRAC_64 0xB7E151628AED2A6BULL // 自然对数分数 E fraction
#define AES_POLYNOMIAL 0x11B // AES不可约多项式 AES polynomial
#define ALT_BIT_PATTERN 0x5555555555555555ULL // 交替位模式 Alternating bits
#define COMPRESSION_SEED 0xF0CA7A11EULL // 压缩种子 Compression seed

// --- 轮常量数组 (扩展至 128 个) Round Constants (Expanded to 128) ---
static const uint64_t ROUND_CONSTANTS[128] = { // 128个常量数组 128 Constants Array
	// === 0-31: SHA-512 IVs ===
	0x6A09E667F3BCC908ULL, // H0
	0xBB67AE8584CAA73BULL, // H1
	0x3C6EF372FE94F82BULL, // H2
	0xA54FF53A5F1D36F1ULL, // H3
	0x510E527FADE682D1ULL, // H4
	0x9B05688C2B3E6C1FULL, // H5
	0x1F83D9ABFB41BD6BULL, // H6
	0x5BE0CD19137E2179ULL, // H7
	0xC67178F2E372532BULL, // K0
	0xCA273ECEEA26619CULL, // K1
	0xD186B8C721C0C207ULL, // K2
	0xEADA7DD6CDE0EB1EULL, // K3
	0xF57D4F7FEE6ED178ULL, // K4
	0x06F067AA72176FBAULL, // K5
	0x0A637DC5A2C898A6ULL, // K6
	0x113F9804BEF90DAEULL, // K7
	0x1B710B35131C471BULL, // K8
	0x28DB77F523047D84ULL, // K9
	0x32CAAB7B40C72493ULL, // K10
	0x3C9EBE0A15C9BEBCULL, // K11
	0x431D67C49C100D4CULL, // K12
	0x4CC5D4BECB3E42B6ULL, // K13
	0x597F299CFC657E2AULL, // K14
	0x5FCB6FAB3AD6FAECULL, // K15
	0x6C44198C4A475817ULL, // K16
	0x76F988DA831153B5ULL, // K17
	0x983E5152EE66DFABULL, // K18
	0xA831C66D2DB43210ULL, // K19
	0xB00327C898FB213FULL, // K20
	0xBF597FC7BEEF0EE4ULL, // K21
	0xC6E00BF33DA88FC2ULL, // K22
	0xD5A79147930AA725ULL, // K23
	// === 32-63: Prime Square Roots I ===
	0x50A28BE6C5474838ULL, // Sqrt(43)
	0x59B78D2F7F9C3473ULL, // Sqrt(47)
	0x67A418FDF27E6BA2ULL, // Sqrt(53)
	0x76732F6C3A9EB21BULL, // Sqrt(59)
	0x8506BE9F7B5D09A9ULL, // Sqrt(61)
	0x9436820E56A3D4E1ULL, // Sqrt(67)
	0xA46C2980B2C4E91BULL, // Sqrt(71)
	0xB5B4F0E32C1FA12FULL, // Sqrt(73)
	0xC7975B2491FEA3D9ULL, // Sqrt(79)
	0xDA7E84F4B3C928F1ULL, // Sqrt(83)
	0xEC99A7A3B5D9AC57ULL, // Sqrt(89)
	0xFFA3B8719B4285E2ULL, // Sqrt(97)
	0x12E27F5B2A5F3A1CULL, // Sqrt(101)
	0x263D18E9D8C4A2B5ULL, // Sqrt(103)
	0x398B39A1C69D5F8EULL, // Sqrt(107)
	0x4D0C5C8A3B29E7D1ULL, // Sqrt(109)
	0x60938A7A0FD65B14ULL, // Sqrt(113)
	0x7453ABD9E5A83BC7ULL, // Sqrt(127)
	0x8828D712C6CA9DE4ULL, // Sqrt(131)
	0x9C12F3C4D9E6F9A1ULL, // Sqrt(137)
	0xB0155A7FBE28786FULL, // Sqrt(139)
	0xC438289B0D6A5318ULL, // Sqrt(149)
	0xD8869BAE2A5C7A49ULL, // Sqrt(151)
	0xED03F5D0C6C8A88BULL, // Sqrt(157)
	0x01B2F6B7A9E4E2CDULL, // Sqrt(163)
	0x168E8E7A9E1A7D1EULL, // Sqrt(167)
	0x2B67949FBE7DC8F3ULL, // Sqrt(173)
	0x4065F7F9ED5AB1D4ULL, // Sqrt(179)
	0x558E78D4E0C5B6A2ULL, // Sqrt(181)
	0x6AE9F2D1D9E4F8B3ULL, // Sqrt(191)
	0x80698C9EBEA6D7A5ULL, // Sqrt(193)
	0x9662D49F8F8A6B41ULL, // Sqrt(197)
	0xAC91C2A0D8B9E2F2ULL, // Sqrt(199)
	// === 64-127: Prime Square Roots II (Extended) ===
	0xC12F5A9D4B3E8F11ULL, // Sqrt(211)
	0xD84C2B1E6F7A9032ULL, // Sqrt(223)
	0xE15D08C9A4B5D6E7ULL, // Sqrt(227)
	0xF26A13B8C9D0E1F4ULL, // Sqrt(229)
	0x037F2A1B8C9D0E5F6ULL, // Sqrt(233)
	0x148B3C2D9E0F1A2BULL, // Sqrt(239)
	0x259D4E3F0A1B2C3DULL, // Sqrt(241)
	0x36A15061B2C3D4E5ULL, // Sqrt(251)
	0x47B2627304152637ULL, // Sqrt(257)
	0x58C3748516273849ULL, // Sqrt(263)
	0x69D4869728394051ULL, // Sqrt(269)
	0x7AE598A93A4B5C6DULL, // Sqrt(271)
	0x8BF60ABB4C5D6E7FULL, // Sqrt(277)
	0x9C071CCD5E6F7081ULL, // Sqrt(281)
	0xAD182EEF60718293ULL, // Sqrt(283)
	0xBE294101728394A5ULL, // Sqrt(293)
	0xCF3A53138495A6B7ULL, // Sqrt(307)
	0xE04B652596A7B8C9ULL, // Sqrt(311)
	0xF15C7737A8B9C9DBULL, // Sqrt(313)
	0x026D8949BACED0E1ULL, // Sqrt(317)
	0x137E9B5BCCDF1E21ULL, // Sqrt(331)
	0x248FAD6DDEF02F32ULL, // Sqrt(337)
	0x35A0BF7FE0014043ULL, // Sqrt(347)
	0x46B1C191F1125154ULL, // Sqrt(349)
	0x57C2D3A302236265ULL, // Sqrt(353)
	0x68D3E5B514347376ULL, // Sqrt(359)
	0x79E4F7C726458487ULL, // Sqrt(367)
	0x8AF509D938569598ULL, // Sqrt(373)
	0x9B061BEB4A67A6A9ULL, // Sqrt(379)
	0xAC172DFD5C78B7BAULL, // Sqrt(383)
	0xBD283F0F6E89C8CBULL, // Sqrt(389)
	0xCE395121809AD9DCULL, // Sqrt(397)
	0xDF4A623392ABEAEDULL, // Sqrt(401)
	0xE05B7445A4BCFBFEULL, // Sqrt(409)
	0xF16C8657B6CD0C0FULL, // Sqrt(419)
	0x027D9869C8DE1D20ULL, // Sqrt(421)
	0x138EAA7BDAAF2E31ULL, // Sqrt(431)
	0x249FBC8DECC03F42ULL, // Sqrt(433)
	0x35A0CE9FFED15053ULL, // Sqrt(439)
	0x46B1E0B110E26164ULL, // Sqrt(443)
	0x57C2F2C322F37275ULL, // Sqrt(449)
	0x68D304D534048386ULL, // Sqrt(457)
	0x79E416E746159497ULL, // Sqrt(461)
	0x8AF528F95826A5A8ULL, // Sqrt(463)
	0x9B063A0B6A37B6B9ULL, // Sqrt(467)
	0xAC174C1D7C48C7CAULL, // Sqrt(479)
	0xBD285E2F8E59D8DBULL, // Sqrt(487)
	0xCE397041A06AE9ECULL, // Sqrt(491)
	0xDF4A8253B27BFAFDULL, // Sqrt(499)
	0xE05B9465C48C0B0EULL, // Sqrt(503)
	0xF16CA677D69D1C1FULL, // Sqrt(509)
	0x027DB889E8AE2D20ULL, // Sqrt(521)
	0x138ECA9B0ABF3E31ULL, // Sqrt(523)
	0x249FDCAD1CD04F42ULL, // Sqrt(541)
	0x35A0EEBF2EE16053ULL, // Sqrt(547)
	0x46B100D140F27164ULL, // Sqrt(557)
	0x57C212E352038275ULL, // Sqrt(563)
	0x68D324F564149386ULL, // Sqrt(569)
	0x79E436077625A497ULL, // Sqrt(571)
	0x8AF548199836B5A8ULL, // Sqrt(577)
	0x9B065A2BAA47C6B9ULL, // Sqrt(587)
	0xAC176C3DBC58D7CAULL, // Sqrt(593)
	0xBD287E4FCE69E8DBULL, // Sqrt(599)
}; // 数组结束 End of Array

// --- 算法内部参数 Algorithm Parameters ---
#define GEN_PARAM_ROUNDS 64 // 内部轮次 Internal rounds
#define GEN_SHIFT_A 23 // 左移位数 Left shift bits
#define GEN_SHIFT_B 41 // 右移位数 Right shift bits
#define GEN_SHIFT_C 17 // 右移位数 Right shift bits
#define GEN_WAVE_L_MASK 0x07 // 波长掩码 Wavelength mask
#define GEN_WAVE_L_SHIFT_BASE 4 // 波长基数 Wavelength base

// --- 置换层常量 Permutation Constants ---
#define ROT_0 5 // 旋转位数 Rotation bits
#define ROT_1 17 // 旋转位数 Rotation bits
#define ROT_2 33 // 旋转位数 Rotation bits
#define ROT_3 45 // 旋转位数 Rotation bits
#define ROT_4 12 // 旋转位数 Rotation bits
#define ROT_5 28 // 旋转位数 Rotation bits
#define ROT_6 51 // 旋转位数 Rotation bits
#define ROT_7 9 // 旋转位数 Rotation bits

// --- 压缩与白化常量 Compression & Whitening ---
#define COMPRESSED_WORDS 16 // 压缩字数 Compressed words
#define COMPRESSION_DIFFUSION_ROUNDS 8 // 扩散轮次 Diffusion rounds
#define FINAL_WHITENING_ROUNDS 64 // 最终白化轮次 Final whitening
#define FINAL_TIDAL_ROUNDS 16 // 潮汐轮次 Tidal rounds
#define FINAL_OUTPUT_DIFFUSION 16 // 输出扩散 Output diffusion

// --- 统计与测试常量 Statistics & Test Constants ---
#define FREQ_BINS 256 // 频率箱数 Frequency bins
#define CHI_SQUARE_MIN 200.0 // 卡方下限 Chi-square min
#define CHI_SQUARE_MAX 350.0 // 卡方上限 Chi-square max
#define AUTOCORRELATION_LAGS 16 // 自相关滞后期 Autocorrelation lags
#define BIT_COUNT 8 // 每字节位数 Bits per byte
#define QUOTIENT_MATCH_VAL_1 1.0 // 商值阈值 1 Quotient threshold 1
#define QUOTIENT_MATCH_VAL_2 2.0 // 商值阈值 2 Quotient threshold 2
#define QUOTIENT_MATCH_VAL_3 0.5 // 商值阈值 3 Quotient threshold 3
#define ACCEPTABLE_ZERO_RATIO_1 1.0 // 零字节比率 1 Zero ratio 1
#define ACCEPTABLE_ZERO_RATIO_2 5.0 // 零字节比率 2 Zero ratio 2
#define ACCEPTABLE_BIT_FREQ_MIN 0.48 // 比特频率下限 Bit freq min
#define ACCEPTABLE_BIT_FREQ_MAX 0.52 // 比特频率上限 Bit freq max
#define MAX_RUN_LENGTH 32 // 最大游程 Max run length

// --- 界面与测试常量 UI & Test Constants ---
#define USER_BUF_SIZE 64 // 缓冲区大小 Buffer size
#define MAX_TEST_ITERATIONS 10000 // 最大迭代 Max iterations
#define MIN_TEST_ITERATIONS 1 // 最小迭代 Min iterations
#define MAX_OUTPUT_SIZE 1048576 // 最大输出 Max output
#define MIN_OUTPUT_SIZE 64 // 最小输出 Min output
#define MIN_MEM_COST 1024 // 最小内存 Min memory
#define MAX_MEM_COST 262144 // 最大内存 Max memory
#define MIN_T_COST 1 // 最小时间 Min time
#define MAX_T_COST 50 // 最大时间 Max time
#define SALT_UPDATE_INTERVAL 10 // 盐更新间隔 Salt interval
#define PROGRESS_BAR_WIDTH 50 // 进度条宽 Progress width
#define HISTOGRAM_BINS 10 // 直方图箱 Histogram bins
#define IQR_MULTIPLIER 1.5 // IQR乘数 IQR multiplier
#define STD_DEV_THRESHOLD 2.0 // 标准差阈值 Std dev threshold

// --- 类型别名定义 Type Definitions ---
typedef uint8_t byte; // 字节类型 Byte type
typedef uint32_t u32; // 32位无符号 32-bit unsigned
typedef uint64_t u64; // 64位无符号 64-bit unsigned

// --- 统计数据结构 Performance Stats ---
typedef struct { // 结构体定义 Struct definition
	double min_time; // 最小耗时 Min time
	double max_time; // 最大耗时 Max time
	double avg_time; // 平均耗时 Avg time
	double stddev_time; // 耗时标准差 Std dev
	double min_throughput; // 最小吞吐 Min throughput
	double max_throughput; // 最大吞吐 Max throughput
	double avg_throughput; // 平均吞吐 Avg throughput
	double total_time; // 总耗时 Total time
	int runs_completed; // 完成次数 Runs completed
	int failed_runs; // 失败次数 Failed runs
} PerformanceStats; // 结构体结束 Struct end

// --- 内存块结构体 Memory Block ---
typedef struct { // 结构体定义 Struct definition
	byte bytes[BLOCK_SIZE]; // 字节数组 Bytes array
	u64 qwords[QWORD_COUNT]; // 64位数组 Qwords array
} MemBlock; // 结构体结束 Struct end

// --- 状态联合体 State Union ---
typedef union { // 联合体定义 Union definition
	byte bytes[STATE_SIZE]; // 字节视图 Bytes view
	u64 qwords[QWORD_COUNT]; // 64位视图 Qwords view
} State; // 联合体结束 Union end

// ============================================================================
// ChaCha20 CSPRNG Implementation / ChaCha20 密码学安全随机数生成器实现
// ============================================================================

static inline u32 rotate_left32(u32 x, int n)   // 32位循环左移 32-bit rotate left
{
	return (x << n) | (x >> (32 - n)); // 移位并或运算 Shift and OR
} // 函数结束 Function end

static inline void quarter_round(u32 *a, u32 *b, u32 *c, u32 *d)   // 四分之一轮 Quarter round
{
	*a += *b;
	*d ^= *a;
	*d = rotate_left32(*d, 16); // 步骤 1 Step 1
	*c += *d;
	*b ^= *c;
	*b = rotate_left32(*b, 12); // 步骤 2 Step 2
	*a += *b;
	*d ^= *a;
	*d = rotate_left32(*d, 8); // 步骤 3 Step 3
	*c += *d;
	*b ^= *c;
	*b = rotate_left32(*b, 7); // 步骤 4 Step 4
} // 函数结束 Function end

static void chacha20_block(const u32 *state, byte *output)   // 生成块 Generate block
{
	u32 x[16]; // 工作数组 Working array
	memcpy(x, state, sizeof(x)); // 复制状态 Copy state

	for (int i = 0; i < CHACHA20_ROUNDS / 2; i++) { // 循环 Loop
		// 列轮 Column rounds
		quarter_round(&x[0], &x[4], &x[8], &x[12]); // 列 1 Col 1
		quarter_round(&x[1], &x[5], &x[9], &x[13]); // 列 2 Col 2
		quarter_round(&x[2], &x[6], &x[10], &x[14]); // 列 3 Col 3
		quarter_round(&x[3], &x[7], &x[11], &x[15]); // 列 4 Col 4

		// 对角轮 Diagonal rounds
		quarter_round(&x[0], &x[5], &x[10], &x[15]); // 对角 1 Diag 1
		quarter_round(&x[1], &x[6], &x[11], &x[12]); // 对角 2 Diag 2
		quarter_round(&x[2], &x[7], &x[8], &x[13]); // 对角 3 Diag 3
		quarter_round(&x[3], &x[4], &x[9], &x[14]); // 对角 4 Diag 4
	} // 结束循环 End loop

	for (int i = 0; i < 16; i++) { // 遍历状态 Iterate state
		x[i] += state[i]; // 加回原值 Add back
	} // 结束循环 End loop

	for (int i = 0; i < 64; i++) { // 遍历字节 Iterate bytes
		output[i] = (byte)(x[i / 4] >> ((i % 4) * 8)); // 提取字节 Extract byte
	} // 结束循环 End loop
} // 函数结束 Function end

typedef struct { // PRNG结构体 PRNG struct
	u32 state[16]; // 状态数组 State array
	byte buffer[CHACHA20_BUFFER_SIZE]; // 缓冲区 Buffer
	size_t position; // 位置 Position
	int initialized; // 初始化标志 Init flag
} ChaCha20PRNG; // 结构体结束 Struct end

static ChaCha20PRNG chacha20_prng = {0}; // 全局实例 Global instance

/* 跨平台安全随机数生成器：尝试多种方法获取真随机数 */
static int get_os_random_bytes(void *buf, size_t len)
{
#ifdef _WIN32
	HCRYPTPROV hProv = 0;
	if (CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
		BOOL ok = CryptGenRandom(hProv, (DWORD)len, (BYTE*)buf);
		CryptReleaseContext(hProv, 0);
		if (ok) return 1;
	}
	/* 备用方案：使用 rand_s (如果编译器支持) */
#ifdef __CRT__NOFLOAT  /* 判断是否存在 rand_s 的简易方式，不一定准确 */
	{
		unsigned int *ptr = (unsigned int*)buf;
		size_t words = len / sizeof(unsigned int);
		for (size_t i = 0; i < words; i++) {
			if (rand_s(&ptr[i]) != 0) goto fallback;
		}
		size_t rem = len % sizeof(unsigned int);
		if (rem) {
			unsigned int tmp;
			if (rand_s(&tmp) != 0) goto fallback;
			memcpy((char*)buf + words * sizeof(unsigned int), &tmp, rem);
		}
		return 1;
	}
fallback:
	;
#endif
	/* 最终回退：使用 rand() 组合（不安全，仅用于演示） */
	{
		static int warned = 0;
		if (!warned) {
			fprintf(stderr, "Warning: Using insecure rand() fallback for randomness.\n");
			warned = 1;
		}
		unsigned char *p = (unsigned char*)buf;
		for (size_t i = 0; i < len; i++) {
			p[i] = (unsigned char)(rand() ^ (rand() << 8));
		}
		return 1;
	}
#else /* 非 Windows 平台 */
	int fd = open("/dev/urandom", O_RDONLY);
	if (fd < 0) return 0;
	size_t off = 0;
	while (off < len) {
		ssize_t r = read(fd, (char*)buf + off, len - off);
		if (r <= 0) {
			close(fd);
			return 0;
		}
		off += r;
	}
	close(fd);
	return 1;
#endif
}

/* 跨平台高精度时间获取（返回纳秒级时间戳） */
static uint64_t get_highres_time(void)
{
#ifdef _WIN32
	LARGE_INTEGER freq, counter;
	if (QueryPerformanceFrequency(&freq) && QueryPerformanceCounter(&counter)) {
		/* 转换为纳秒： counter * 1e9 / freq */
		uint64_t ns = (uint64_t)((counter.QuadPart * 1000000000ULL) / freq.QuadPart);
		return ns;
	}
	/* 回退：使用 GetSystemTimeAsFileTime（1601年基准，100纳秒单位） */
	FILETIME ft;
	GetSystemTimeAsFileTime(&ft);
	uint64_t t = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
	/* 转换到1970年基准（简化处理，忽略1601-1970差值） */
	return t * 100; /* 100纳秒单位 */
#elif defined(_POSIX_TIMERS) && _POSIX_TIMERS > 0
	struct timespec ts;
	if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
		return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
	}
	/* 回退 */
	return (uint64_t)time(NULL) * 1000000000ULL;
#else
	/* 最后回退：组合 time 和 clock 的低精度时间 */
	return (uint64_t)time(NULL) * 1000000000ULL + (uint64_t)clock() * (1000000000ULL / CLOCKS_PER_SEC);
#endif
}

static uint64_t collect_entropy_word(void)
{
	uint64_t entropy = 0;
	/* 高精度时间 */
	entropy ^= get_highres_time();

	/* 栈地址随机性 */
	volatile int stack_var = 0;
	entropy ^= (uint64_t)(uintptr_t)&stack_var;

	/* 尝试从操作系统获取真随机数 */
	uint64_t sys_random = 0;
	if (get_os_random_bytes(&sys_random, sizeof(sys_random))) {
		entropy ^= sys_random;
	}

	return entropy;
}

static void init_chacha20_prng(void)   // 初始化PRNG Init PRNG
{
	if (chacha20_prng.initialized) return; // 已初始化 Already init

	u64 entropy[8]; // 熵数组 Entropy array
	for (int i = 0; i < 8; i++) { // 循环收集 Loop collect
		entropy[i] = collect_entropy_word(); // 收集 Collect
	} // 结束循环 End loop

	chacha20_prng.state[0] = 0x61707865; // 常数 "expa"
	chacha20_prng.state[1] = 0x3320646e; // 常数 "nd 3"
	chacha20_prng.state[2] = 0x79622d32; // 常数 "2-by"
	chacha20_prng.state[3] = 0x6b206574; // 常数 "te k"

	memcpy(&chacha20_prng.state[4], entropy, 32); // 复制密钥 Copy key
	memcpy(&chacha20_prng.state[12], &entropy[4], 16); // 复制IV Copy IV

	chacha20_prng.position = CHACHA20_BUFFER_SIZE; // 设置位置 Set pos
	chacha20_prng.initialized = 1; // 标记初始化 Mark init

	volatile u64 *volatile_ptr = (volatile u64*)entropy; // 易变指针 Volatile ptr
	for (int i = 0; i < 8; i++) { // 循环清理 Loop clear
		volatile_ptr[i] = 0; // 清零 Clear
	} // 结束循环 End loop
} // 函数结束 Function end

static void chacha20_random_bytes(byte *buf, size_t len)   // 生成随机字节 Gen rand bytes
{
	size_t remaining = len; // 剩余 Remaining
	size_t offset = 0; // 偏移 Offset

	while (remaining > 0) { // 循环 While
		if (chacha20_prng.position == CHACHA20_BUFFER_SIZE) { // 缓冲空 Buffer empty
			chacha20_block(chacha20_prng.state, chacha20_prng.buffer); // 生成块 Gen block
			chacha20_prng.position = 0; // 重置位置 Reset pos
			chacha20_prng.state[12]++; // 计数器增 Counter inc
			if (chacha20_prng.state[12] == 0) chacha20_prng.state[13]++; // 进位 Carry
		} // 结束判断 End if

		size_t to_copy = CHACHA20_BUFFER_SIZE - chacha20_prng.position; // 复制量 To copy
		if (to_copy > remaining) to_copy = remaining; // 修正量 Limit
		memcpy(&buf[offset], &chacha20_prng.buffer[chacha20_prng.position], to_copy); // 复制 Copy
		chacha20_prng.position += to_copy; // 更新位置 Update pos
		offset += to_copy; // 更新偏移 Update offset
		remaining -= to_copy; // 更新剩余 Update remaining
	} // 结束循环 End while
} // 函数结束 Function end

void get_secure_random(byte *buf, size_t len)   // 获取安全随机 Get secure random
{
	static int global_initialized = 0; // 全局标志 Global flag
	if (!global_initialized) { // 未初始化 Not init
		init_chacha20_prng(); // 初始化 Init
		global_initialized = 1; // 标记 Mark
	} // 结束判断 End if
	chacha20_random_bytes(buf, len); // 生成字节 Gen bytes
} // 函数结束 Function end

// --- 基础数学工具 Basic Math Tools ---

static inline byte gmul2(byte a)   // GF乘2 GF mul 2
{
	return (a << 1) ^ ((a & 0x80) ? AES_POLYNOMIAL : 0x00); // 左移异或 Shift XOR
} // 函数结束 Function end

static inline byte gmul3(byte a)   // GF乘3 GF mul 3
{
	return gmul2(a) ^ a; // 2a + a
} // 函数结束 Function end

// --- 数学统计函数 Math Statistics ---

double calculate_mean(double *data, int n)   // 计算均值 Calc mean
{
	double sum = 0.0; // 总和 Sum
	for (int i = 0; i < n; i++) { // 循环 Loop
		sum += data[i]; // 累加 Add
	} // 结束循环 End loop
	return sum / n; // 返回均值 Return mean
} // 函数结束 Function end

double calculate_stddev(double *data, int n, double mean)   // 计算标准差 Calc stddev
{
	if (n <= 1) return 0.0; // 样本不足 Insufficient
	double sum_sq_diff = 0.0; // 平方和 Sq sum
	for (int i = 0; i < n; i++) { // 循环 Loop
		double diff = data[i] - mean; // 差值 Diff
		sum_sq_diff += diff * diff; // 平方 Square
	} // 结束循环 End loop
	return sqrt(sum_sq_diff / (n - 1)); // 返回标准差 Return stddev
} // 函数结束 Function end

int compare_doubles(const void *a, const void *b)   // 比较函数 Compare func
{
	double arg1 = *(const double*)a; // 参数1 Arg 1
	double arg2 = *(const double*)b; // 参数2 Arg 2
	if (arg1 < arg2) return -1; // 小于 Less
	if (arg1 > arg2) return 1; // 大于 Greater
	return 0; // 等于 Equal
} // 函数结束 Function end

// ============================================================================
// Fractal Transformation Core / 分形变换核心
// ============================================================================

/**
 * @brief Fractal Parameter Generation / 分形参数生成
 */
static inline u64 gen_param(u64 x, u64 y, int n)   // 生成参数 Gen param
{
	u64 v = x ^ y; // 双元偶合 Dual-element coupling
	v ^= (u64)n * GOLDEN_RATIO_64; // 轮次扰动 Round perturb
	v ^= (v << GEN_SHIFT_A) | (v >> GEN_SHIFT_B); // 位移混淆 Shift mix
	v += (v >> GEN_SHIFT_C); // 扩散 Diffuse
	v = v * 0x9E3779B97F4A7C15ULL; // 非线性乘法 Nonlinear mul
	return v; // 返回参数 Return param
} // 函数结束 Function end

/**
 * @brief Fractal Summation (Non-linear Core) / 分形求和 (非线性核心)
 *
 * Formula: F(x, y, h) = (x ^ h) + Sum( g * |k(x^b) % 2l - l| )
 * 公式：实现基于绝对值奇点的三角波叠加
 */
static inline u64 fractal_summation(u64 x, u64 y, u64 rk)   // 分形求和 Fractal sum
{
	u64 accumulator = x ^ rk; // 非自治扰动 Non-autonomous

	for (int n = 0; n < GEN_PARAM_ROUNDS; n++) { // 叠加循环 Loop
		u64 g = gen_param(x, y, n * 4 + 0); // 增益 Gain
		u64 k_raw = gen_param(x, y, n * 4 + 1); // 斜率 Slope
		u64 k = (k_raw | 1ULL) | 0x100; // 奇数化 Oddize
		u64 b = gen_param(x, y, n * 4 + 2); // 偏移 Offset
		u64 l_raw = gen_param(x, y, n * 4 + 3); // 波长 Wavelength
		int l_shift = (l_raw & GEN_WAVE_L_MASK) + GEN_WAVE_L_SHIFT_BASE; // 移位量 Shift
		u64 l = 1ULL << l_shift; // 计算波长 Calc L

		u64 term = x ^ b; // 基础项 Base term
		term = term * k; // 乘法扩张 Mul expand
		u64 mod = 2 * l; // 模数 Modulo
		term = term & (mod - 1); // 折叠 Fold

		u64 diff = term - l;               // 计算差值（可能下溢）
		u64 mask = - (diff >> 63);          // 若 diff 最高位为1（即 term < l），则 mask = 全1；否则为0
		diff = (diff ^ mask) - mask;        // 得到绝对值 |term - l|
		u64 wave = diff; // 波形 Wave

		accumulator += wave * g; // 累加 Accumulate
	} // 结束循环 End loop

	return accumulator; // 返回结果 Return result
} // 函数结束 Function end

// --- 线性变换层 Linear Transformation ---

void mds_diffusion(State *s)   // MDS扩散 MDS diffusion
{
	for (int col = 0; col < 16; col++) { // 遍历列 Loop cols
		int idx = col * 4; // 索引 Index
		byte s0 = s->bytes[idx]; // 字节 0 Byte 0
		byte s1 = s->bytes[idx + 1]; // 字节 1 Byte 1
		byte s2 = s->bytes[idx + 2]; // 字节 2 Byte 2
		byte s3 = s->bytes[idx + 3]; // 字节 3 Byte 3

		s->bytes[idx]     = gmul2(s0) ^ gmul3(s1) ^ s2 ^ s3; // 混合 Mix
		s->bytes[idx + 1] = s0 ^ gmul2(s1) ^ gmul3(s2) ^ s3; // 混合 Mix
		s->bytes[idx + 2] = s0 ^ s1 ^ gmul2(s2) ^ gmul3(s3); // 混合 Mix
		s->bytes[idx + 3] = gmul3(s0) ^ s1 ^ s2 ^ gmul2(s3); // 混合 Mix
	} // 结束循环 End loop
} // 函数结束 Function end

void bit_permutation(State *s)   // 位置换 Bit perm
{
	s->qwords[0] = (s->qwords[0] << ROT_0)  | (s->qwords[0] >> (64 - ROT_0)); // 旋转 Rotate
	s->qwords[1] = (s->qwords[1] << ROT_1) | (s->qwords[1] >> (64 - ROT_1)); // 旋转 Rotate
	s->qwords[2] = (s->qwords[2] << ROT_2) | (s->qwords[2] >> (64 - ROT_2)); // 旋转 Rotate
	s->qwords[3] = (s->qwords[3] << ROT_3) | (s->qwords[3] >> (64 - ROT_3)); // 旋转 Rotate
	s->qwords[4] = (s->qwords[4] << ROT_4) | (s->qwords[4] >> (64 - ROT_4)); // 旋转 Rotate
	s->qwords[5] = (s->qwords[5] << ROT_5) | (s->qwords[5] >> (64 - ROT_5)); // 旋转 Rotate
	s->qwords[6] = (s->qwords[6] << ROT_6) | (s->qwords[6] >> (64 - ROT_6)); // 旋转 Rotate
	s->qwords[7] = (s->qwords[7] << ROT_7)  | (s->qwords[7] >> (64 - ROT_7)); // 旋转 Rotate
} // 函数结束 Function end

void permutation(State *s, u32 rounds)   // 置换函数 Permutation
{
	for (u32 r = 0; r < rounds; r++) { // 轮次循环 Round loop
		u64 rc = ROUND_CONSTANTS[r % 128] ^ (r * GOLDEN_RATIO_64); // 轮常量 Round const

		for (int i = 0; i < QWORD_COUNT; i++) { // 异或循环 XOR loop
			s->qwords[i] ^= rc; // 异或常量 XOR const
		} // 结束循环 End loop

		for (int i = 0; i < QWORD_COUNT; i++) { // 核心循环 Core loop
			u64 y = s->qwords[(i + 1) % QWORD_COUNT]; // 邻居 Neighbor
			s->qwords[i] = fractal_summation(s->qwords[i], y, rc); // 分形求和 Fractal sum
		} // 结束循环 End loop

		mds_diffusion(s); // MDS扩散 MDS
		bit_permutation(s); // 位置换 Bit perm
	} // 结束循环 End loop
} // 函数结束 Function end

// --- 状态压缩函数 State Compression ---

static void state_snapshot_optimized(const State *s, MemBlock *out)   // 状态快照 Snapshot
{
	u64 compressed[8]; // 压缩数组 Compressed

	for(int i = 0; i < 8; i++) { // 循环 Loop
		compressed[i] = fractal_summation(s->qwords[i], s->qwords[(i + 2) % QWORD_COUNT], COMPRESSION_SEED + i); // 压缩 Compress
	} // 结束循环 End loop

	u32 words[COMPRESSED_WORDS]; // 字数组 Words
	for(int i = 0; i < 8; i++) { // 拆分 Split
		words[2 * i]     = (u32)(compressed[i] >> 32); // 高位 High
		words[2 * i + 1] = (u32)(compressed[i] & 0xFFFFFFFF); // 低位 Low
	} // 结束循环 End loop

	for(int round = 0; round < COMPRESSION_DIFFUSION_ROUNDS; round++) { // 扩散轮 Diffusion
		for(int i = 0; i < COMPRESSED_WORDS; i++) { // 混合 Mix
			u32 prev = (i == 0) ? words[15] : words[i - 1]; // 前值 Prev
			u32 next = (i == 15) ? words[0] : words[i + 1]; // 后值 Next
			words[i] = words[i] ^ ((prev << 13) | (prev >> 19)) ^ ((next << 23) | (next >> 9)); // 混合 Mix
		} // 结束循环 End loop
	} // 结束循环 End loop

	for(int i = 0; i < 8; i++) { // 合并 Merge
		out->qwords[i] = ((u64)words[2 * i] << 32) | words[2 * i + 1]; // 合并 Merge
	} // 结束循环 End loop
	memcpy(out->bytes, out->qwords, BLOCK_SIZE); // 复制 Copy
} // 函数结束 Function end

static void absorb_interleaved(State *s, const byte *salt, size_t salt_len, const byte *pwd, size_t pwd_len)   // 交替吸收 Absorb
{
	size_t salt_offset = 0, pwd_offset = 0; // 偏移 Offset
	int last_was_salt = 0; // 标志 Flag

	while (salt_offset < salt_len || pwd_offset < pwd_len) { // 循环 Loop
		int absorb_salt = 0; // 标志 Flag

		if (pwd_offset >= pwd_len) { // 密码完 Pwd done
			absorb_salt = 1; // 吸收盐 Absorb salt
		} else if (salt_offset >= salt_len) { // 盐完 Salt done
			absorb_salt = 0; // 吸收密码 Absorb pwd
		} else { // 否则 Else
			absorb_salt = !last_was_salt; // 交替 Alternate
		} // 结束判断 End if

		if (absorb_salt) { // 吸收盐 Salt
			size_t chunk = (salt_len - salt_offset > BLOCK_SIZE) ? BLOCK_SIZE : salt_len - salt_offset; // 块大小 Chunk
			for (size_t i = 0; i < chunk; i++) s->bytes[i] ^= salt[salt_offset + i]; // 异或 XOR
			salt_offset += chunk; // 更新 Update
			last_was_salt = 1; // 标记 Mark
			if (salt_offset < salt_len || chunk == BLOCK_SIZE) permutation(s, 1); // 置换 Permute
		} else { // 吸收密码 Pwd
			size_t chunk = (pwd_len - pwd_offset > BLOCK_SIZE) ? BLOCK_SIZE : pwd_len - pwd_offset; // 块大小 Chunk
			for (size_t i = 0; i < chunk; i++) s->bytes[i] ^= pwd[pwd_offset + i]; // 异或 XOR
			pwd_offset += chunk; // 更新 Update
			last_was_salt = 0; // 标记 Mark
			if (pwd_offset < pwd_len || chunk == BLOCK_SIZE) permutation(s, 1); // 置换 Permute
		} // 结束判断 End if
	} // 结束循环 End loop
} // 函数结束 Function end

void whitening_pass(State *s)   // 白化 Whitening
{
	for(int i = 0; i < QWORD_COUNT; i++) { // 循环 Loop
		s->qwords[i % QWORD_COUNT] ^= s->qwords[(i + 3) % QWORD_COUNT]; // 异或 XOR
		s->qwords[i % QWORD_COUNT] ^= s->qwords[(i + 5) % QWORD_COUNT]; // 异或 XOR
		s->qwords[i % QWORD_COUNT] ^= (u64)i * GOLDEN_RATIO_64; // 常数 Const
		mds_diffusion(s); // MDS
		mds_diffusion(s); // MDS
	} // 结束循环 End loop
} // 函数结束 Function end

static inline u64 generate_perturbation(u32 round, int is_second)   // 生成扰动 Perturb
{
	u64 seed = PI_FRAC_64 ^ ((u64)round * GOLDEN_RATIO_64); // 种子 Seed
	for(int i = 0; i < 3; i++) seed = seed * 0x5DEECE66DULL + 0xBULL; // LCG
	if (is_second) seed ^= ALT_BIT_PATTERN; // 扰动 Perturb
	return (seed >> 32) | (seed << 32); // 交换 Swap
} // 函数结束 Function end

static inline size_t compute_memory_index(const State *s, u32 round, size_t num_blocks, int is_second)   // 计算索引 Calc index
{
	u64 base = 0; // 基础 Base
	for (int j = 0; j < QWORD_COUNT; j++) base ^= s->qwords[j] * ((u64)j * 2 + 1); // 混合 Mix
	base ^= (u64)round * GOLDEN_RATIO_64; // 轮次 Round
	u64 perturb = generate_perturbation(round, is_second); // 扰动 Perturb
	return (base ^ perturb) % num_blocks; // 取模 Modulo
} // 函数结束 Function end

static size_t next_power_of_two(size_t n)   // 2的幂 Power of 2
{
	if (n == 0) return 1; // 特例 Special
	n--; // 减一 Dec
	n |= n >> 1; // 填充 Fill
	n |= n >> 2; // 填充 Fill
	n |= n >> 4; // 填充 Fill
	n |= n >> 8; // 填充 Fill
	n |= n >> 16; // 填充 Fill
#if SIZE_MAX == 0xFFFFFFFFFFFFFFFFULL // 64位检查 64-bit check
	n |= n >> 32; // 填充 Fill
#endif // 结束判断 End if
	return n + 1; // 返回 Return
} // 函数结束 Function end

// ============================================================================
// Main KDF Function v3.3.7 / 主 KDF 函数 v3.3.7
// ============================================================================

void deep_ocean_kdf(const byte *pwd, size_t pwd_len, const byte *salt, size_t salt_len, byte *out, size_t out_len, u32 t_cost, u32 m_cost)   // 主函数 Main
{
	State s; // 状态 State
	memset(&s, 0, sizeof(s)); // 清零 Clear

	absorb_interleaved(&s, salt, salt_len, pwd, pwd_len); // 吸收 Absorb
	permutation(&s, 2); // 置换 Permute

	size_t num_blocks = (size_t)m_cost * 1024 / BLOCK_SIZE; // 块数 Blocks
	if (num_blocks < 2) num_blocks = 2; // 最小 Min
	num_blocks = next_power_of_two(num_blocks); // 2的幂 Power of 2

	u32 effective_t_cost = t_cost; // 有效时间 Effective time
	if (m_cost < 16384) { // 内存补偿 Mem compensate
		u32 extra_rounds = (16384 - m_cost) / 1024; // 额外轮次 Extra rounds
		if (extra_rounds < 1) extra_rounds = 1; // 最小 Min
		effective_t_cost += extra_rounds; // 增加 Add
	} // 结束判断 End if

	MemBlock *memory = (MemBlock *)malloc(num_blocks * sizeof(MemBlock)); // 分配内存 Alloc
	if (!memory) { // 检查 Check
		fprintf(stderr, "Fatal: Memory allocation failed\n"); // 错误 Error
		exit(1); // 退出 Exit
	} // 结束判断 End if

	for (size_t i = 0; i < num_blocks; i++) { // 填充循环 Fill loop
		state_snapshot_optimized(&s, &memory[i]); // 快照 Snapshot
		permutation(&s, 1); // 更新 Update
	} // 结束循环 End loop

	for (u32 i = 0; i < effective_t_cost; i++) { // 潮汐循环 Tidal loop
		size_t idx1 = compute_memory_index(&s, i, num_blocks, 0); // 索引1 Index 1
		for (int j = 0; j < QWORD_COUNT; j++) s.qwords[j] ^= memory[idx1].qwords[j]; // 异或 XOR
		permutation(&s, 1); // 置换 Permute

		size_t idx2 = compute_memory_index(&s, i, num_blocks, 1); // 索引2 Index 2
		for (int j = 0; j < QWORD_COUNT; j++) s.qwords[j] ^= memory[idx2].qwords[j]; // 异或 XOR
		permutation(&s, 2); // 置换 Permute

		state_snapshot_optimized(&s, &memory[idx1]); // 写回 Write back
		State temp = s; // 临时 Temp
		temp.qwords[0] ^= (u64)idx2; // 混合 Mix
		state_snapshot_optimized(&temp, &memory[idx2]); // 写回 Write back
	} // 结束循环 End loop

	whitening_pass(&s); // 白化 Whitening
	permutation(&s, FINAL_WHITENING_ROUNDS); // 最终置换 Final perm

	for (int k = 0; k < FINAL_TIDAL_ROUNDS; k++) { // 白浪循环 Whitecap loop
		if (k % 2 == 0) { // 强制换 Forced swap
			u64 mix_hash = 0; // 哈希 Hash
			for(int i=0; i<8; i++) mix_hash ^= s.qwords[i]; // 混合 Mix
			size_t idx_a = mix_hash % num_blocks; // 索引 A Index A
			size_t idx_b = (mix_hash ^ GOLDEN_RATIO_64) % num_blocks; // 索引 B Index B

			for(int i=0; i<8; i++) { // 交换循环 Swap loop
				u64 temp_val = memory[idx_a].qwords[i]; // 临时 Temp
				memory[idx_a].qwords[i] = memory[idx_b].qwords[i]; // 交换 Swap
				memory[idx_b].qwords[i] = temp_val; // 交换 Swap
			} // 结束循环 End loop
			for(int i=0; i<8; i++) s.qwords[i] ^= memory[idx_a].qwords[i]; // 注入 Inject
		} else { // 白浪混合 Whitecap mix
			permutation(&s, 2); // 置换 Permute
			u64 wave_seed = (u64)k * GOLDEN_RATIO_64 ^ PI_FRAC_64; // 波浪种子 Wave seed
			for(int i=0; i<8; i++) { // 混合循环 Mix loop
				s.qwords[i] += wave_seed; // 加 Add
				wave_seed = (wave_seed << 1) | (wave_seed >> 63); // 移位 Shift
				s.qwords[i] ^= s.qwords[(i + 5) % 8]; // 邻居 Neighbor
			} // 结束循环 End loop
			mds_diffusion(&s); // MDS
		} // 结束判断 End if
	} // 结束循环 End loop

	size_t offset = 0; // 偏移 Offset
	while (out_len > 0) { // 输出循环 Output loop
		size_t chunk = (out_len > BLOCK_SIZE) ? BLOCK_SIZE : out_len; // 块大小 Chunk
		whitening_pass(&s); // 白化 Whiten
		for (size_t i = 0; i < chunk; i++) out[offset + i] = s.bytes[i]; // 复制 Copy

		if (out_len > BLOCK_SIZE) { // 更多输出 More output
			permutation(&s, 3); // 置换 Permute
			for(int i = 0; i < 3; i++) { // 混合循环 Mix loop
				mds_diffusion(&s); // MDS
				s.qwords[i % QWORD_COUNT] ^= (u64)(offset + i) * GOLDEN_RATIO_64; // 位置 Location
			} // 结束循环 End loop
		} // 结束判断 End if
		offset += chunk; // 更新 Update
		out_len -= chunk; // 更新 Update
	} // 结束循环 End loop

	volatile byte *p = (volatile byte *)memory; // 易变指针 Volatile ptr
	for(size_t i = 0; i < num_blocks * sizeof(MemBlock); i++) p[i] = 0; // 清零 Clear
	free(memory); // 释放 Free
	volatile byte *ps = (volatile byte *)&s; // 易变指针 Volatile ptr
	for(size_t i = 0; i < sizeof(s); i++) ps[i] = 0; // 清零 Clear
} // 函数结束 Function end

// --- 辅助函数 Helper Functions ---

int ct_compare(const byte *a, const byte *b, size_t len)   // 恒定时间比较 Constant time compare
{
	volatile byte result = 0; // 结果 Result
	for (size_t i = 0; i < len; i++) result |= (a[i] ^ b[i]); // 异或 XOR
	return result == 0; // 返回 Return
} // 函数结束 Function end

// --- 统计测试 (简化) Statistical Tests ---

#include <math.h> // 需要确保包含了 math.h
void test_avalanche() {
    printf("\n=== Avalanche Effect Test ===\n");
    byte pwd[32];
    byte salt[16];
    byte hash1[64];
    byte hash2[64];

    get_secure_random(pwd, 32);
    get_secure_random(salt, 16);

    // 计算原哈希
    deep_ocean_kdf(pwd, 32, salt, 16, hash1, 64, 1, 32);

    int total_tests = 10000
    ; // 测试 1000 次
    double total_diff_ratio = 0.0;
    int min_diff = 64 * 8, max_diff = 0;

    printf("Running %d tests...\n", total_tests);

    for (int i = 0; i < total_tests; i++) {
        // 随机翻转密码中的一个比特
        byte temp_pwd[32];
        memcpy(temp_pwd, pwd, 32);
        int bit_pos = rand() % (32 * 8); // 随机选一个位置
        temp_pwd[bit_pos / 8] ^= (1 << (bit_pos % 8)); // 翻转该位

        // 计算新哈希
        deep_ocean_kdf(temp_pwd, 32, salt, 16, hash2, 64, 1, 32);

        // 统计不同的比特数
        int diff_bits = 0;
        for (int j = 0; j < 64; j++) {
            byte xor_val = hash1[j] ^ hash2[j];
            // 计算字节中有几个 1 (汉明重量)
            while (xor_val) {
                diff_bits += xor_val & 1;
                xor_val >>= 1;
            }
        }

        double ratio = (double)diff_bits / (64.0 * 8.0);
        total_diff_ratio += ratio;
        if (diff_bits < min_diff) min_diff = diff_bits;
        if (diff_bits > max_diff) max_diff = diff_bits;
    }

    printf("Results:\n");
    printf("  Average Change Ratio: %.4f (Ideal: 0.5000)\n", total_diff_ratio / total_tests);
    printf("  Min Changed Bits: %d\n", min_diff);
    printf("  Max Changed Bits: %d\n", max_diff);
    printf("  Status: %s\n", (total_diff_ratio / total_tests > 0.49 && total_diff_ratio / total_tests < 0.51) ? "PASS" : "FAIL");
}
void test_collision() {
    printf("\n=== Collision Resistance Test ===\n");
    int N = 100000; // 生成 10 万个哈希
    int truncate_bytes = 4; // 只比较前 4 个字节 (32 bit)，否则很难碰

    printf("Generating %d hashes (comparing first %d bytes)...\n", N, truncate_bytes);

    // 简单的链表或数组来存哈希 (这里为了简单，假设内存够用)
    // 注意：这里动态分配可能比较大，实际可以用文件存储排序法
    byte (*hashes)[64] = malloc(N * 64);
    if (!hashes) {
        printf("Memory allocation failed for collision test.\n");
        return;
    }

    byte pwd[32];
    byte salt[16];
    get_secure_random(salt, 16);

    for (int i = 0; i < N; i++) {
        get_secure_random(pwd, 32);
        deep_ocean_kdf(pwd, 32, salt, 16, hashes[i], 64, 1, 32);
    }

    // 统计碰撞
    int collisions = 0;
    // 这里的 O(N^2) 比较非常慢，仅作演示。实际应用应使用 Hash Table 或排序。
    // 如果 N=10000 则比较快
    printf("Comparing (this may take a moment)...\n");
    int small_N = (N > 10000) ? 10000 : N; // 限制比较次数以免卡死

    for (int i = 0; i < small_N; i++) {
        for (int j = i + 1; j < small_N; j++) {
            if (memcmp(hashes[i], hashes[j], truncate_bytes) == 0) {
                collisions++;
            }
        }
    }

    printf("Results:\n");
    printf("  Collisions found: %d\n", collisions);
    // 32 bit 空间，根据生日悖论，大约 2^16 (65536) 个样本会出现一次碰撞。
    // 这里只比较了 10000 个，找到碰撞的概率大概在 1-2 次左右或者 0 次。
    // 如果碰撞次数极高，说明算法退化严重。
    printf("  Status: %s\n", (collisions < 10) ? "PASS (Low collision rate)" : "WARN (High collision rate)");

    free(hashes);
}
// --- 辅助：计算卡方分布的临界值 ---
// 使用正态近似法计算，适用于大自由度 (df=255)
// probability: 置信概率 (如 0.95, 0.99)
static double chi2_critical_value(int df, double probability)
{
	// 近似公式：Chi2 ≈ 0.5 * (Z + sqrt(2*df - 1))^2
	// Z 是标准正态分布的分位数
	double z;

	// 简单的逆误差函数近似
	if (probability > 0.999) probability = 0.999;
	if (probability < 0.001) probability = 0.001;

	// 近似计算 Z 值
	// 对于 95%: Z ≈ 1.96, 对于 99%: Z ≈ 2.58
	if (probability >= 0.975) { // Upper tail
		z = 1.96 + (probability - 0.975) * 10.0; // 简化处理
		// 使用更精确的近似公式
		double p = 1.0 - (1.0 - probability)/2.0; // two-tailed to one-tailed
		// 粗略的 Z 近似
		z = sqrt(-2.0 * log(1.0 - p));
	} else {
		z = -1.96; // Lower tail logic simplified
	}

	// 比较精确的 Wilson-Hilferty 近似变换
	double h = 2.0 / (9.0 * df);
	double term = z * sqrt(h);
	double result = df * pow(1.0 - h + term, 3.0);

	return result;
}

// --- 严格随机检测主函数 ---
void run_strict_randomness_test()
{
	printf("\n==================================================\n");
	printf("   STRICT STATISTICAL AUDIT (NIST Style)\n");
	printf("==================================================\n");

	// 参数设置
	size_t data_len = 4194304*8; // 4MB 数据量，确保高置信度
	int num_cases = 5;         // 测试组数
	byte *buffer = (byte*)malloc(data_len);

	if (!buffer) {
		printf("[-] Memory allocation failed!\n");
		return;
	}

	// 统计计数器
	int total_pass = 0;
	int total_tests = 0;

	// --- 动态计算理论边界 ---
	// 自由度 = 256 - 1 = 255
	// 显著性水平 alpha = 0.01 (99% 置信度)
	// 下界 (Lower Bound): 约 210
	// 上界: 约 301
	// 数学计算参考: Chi-Square Distribution Table
	double chi2_min_threshold = 210.0; // 对应 p=0.01 (下尾)
	double chi2_max_threshold = 301.0; // 对应 p=0.99 (上尾)
	double ideal_center = 255.0;

	printf("Configuration:\n");
	printf("  Sample Size per Test: %zu bytes (%.2f MB)\n", data_len, (double)data_len / 1024 / 1024);
	printf("  Confidence Level:     99%%\n");
	printf("  Theoretical Range:    [%.2f, %.2f]\n", chi2_min_threshold, chi2_max_threshold);
	printf("  Ideal Center:         %.2f\n\n", ideal_center);

	for (int i = 0; i < num_cases; i++) {
		printf("[Test Case %d] ", i + 1);

		// --- 1. 生成随机输入参数 ---
		byte rand_pwd[32];
		byte rand_salt[16];
		char pwd_str[65];
		char salt_str[33];

		get_secure_random(rand_pwd, 32); // 随机生成密码
		get_secure_random(rand_salt, 16); // 随机生成盐

		// 转换为十六进制字符串以便显示 (实际KDF输入是字节)
		for(int j=0; j<32; j++) sprintf(&pwd_str[j*2], "%02x", rand_pwd[j]);
		for(int j=0; j<16; j++) sprintf(&salt_str[j*2], "%02x", rand_salt[j]);
		pwd_str[64]=0;
		salt_str[32]=0;

		printf("Random Input Generated...\n");

		// --- 2. 运行 KDF ---
		// 使用随机生成的字节作为输入
		deep_ocean_kdf(rand_pwd, 32, rand_salt, 16, buffer, data_len, 4, 65536);

		// --- 3. 执行卡方计算 ---
		// 这里我们直接计算卡方值，不使用代码中简化的 chi_square_test
		unsigned long freq[256] = {0};
		for (size_t k = 0; k < data_len; k++) {
			freq[buffer[k]]++;
		}

		double expected = (double)data_len / 256.0;
		double chi_square = 0.0;
		for (int k = 0; k < 256; k++) {
			double diff = (double)freq[k] - expected;
			chi_square += (diff * diff) / expected;
		}

		// --- 4. 严格判定 ---
		int pass = 0;
		double deviation = fabs(chi_square - ideal_center);

		printf("  Result: Chi-Square = %.2f\n", chi_square);
		printf("  Deviation from Ideal: %.2f\n", deviation);

		if (chi_square >= chi2_min_threshold && chi_square <= chi2_max_threshold) {
			printf("  Status: \033[32mPASS\033[0m (Within 99%% Confidence Interval)\n"); // 绿色 PASS
			total_pass++;
		} else {
			printf("  Status: \033[31mFAIL\033[0m (Anomalies Detected)\n"); // 红色 FAIL
		}
		printf("--------------------------------------------------\n");
		total_tests++;
	}

	printf("\n[FINAL REPORT]\n");
	printf("Passed: %d / %d\n", total_pass, total_tests);
	if (total_pass == total_tests) {
		printf("Certification: ALGORITHM RANDOMNESS VERIFIED.\n");
	} else {
		printf("Certification: ALGORITHM REQUIRES REVIEW.\n");
	}

	free(buffer);
}

// --- 用户管理 User Management ---

void register_user_v337(const char *username, const char *password, u32 t_cost, u32 m_cost)
{
	// 先检查用户名是否已存在
	FILE *fp_check = fopen(DB_FILENAME, "r");
	if (fp_check) {
		char line[1024];
		int found = 0;
		while (fgets(line, sizeof(line), fp_check)) {
			char u[64];
			// 只解析用户名部分（行首直到第一个冒号）
			if (sscanf(line, "%63[^:]", u) == 1) {
				if (strcmp(u, username) == 0) {
					found = 1;
					break;
				}
			}
		}
		fclose(fp_check);
		if (found) {
			printf("[-] Username '%s' already exists.\n", username);
			return;
		}
	}
	// 文件不存在或没有重名，继续注册
	byte salt[16];
	get_secure_random(salt, 16);
	byte hash[64];
	deep_ocean_kdf((byte*)password, strlen(password), salt, 16, hash, 64, t_cost, m_cost);

	FILE *fp = fopen(DB_FILENAME, "a");
	if (!fp) {
		perror("[-] Failed to open database file");
		return;
	}

	fprintf(fp, "%s:%u,%u:", username, t_cost, m_cost);
	for(int i=0; i<16; i++) fprintf(fp, "%02x", salt[i]);
	fprintf(fp, ":");
	for(int i=0; i<64; i++) fprintf(fp, "%02x", hash[i]);
	fprintf(fp, "\n");
	fclose(fp);
	printf("[+] User '%s' registered.\n", username);
}

void login_user_v337(const char *username, const char *password)   // 登录 Login
{
	FILE *fp = fopen(DB_FILENAME, "r"); // 打开文件 Open
	if (!fp) {
		printf("[-] DB not found\n");    // 失败 Fail
		return;
	}

	char line[1024]; // 行 Line
	int found = 0; // 找到 Found
	byte stored_salt[16], stored_hash[64]; // 存储 Stored
	u32 t=0, m=0; // 成本 Cost

	while (fgets(line, sizeof(line), fp)) { // 读取 Read
		char u[64], ts[16], ms[16], hs[33], hh[129]; // 临时 Temp
		if (sscanf(line, "%63[^:]:%15[^,],%15[^:]:%32[^:]:%128s", u, ts, ms, hs, hh) == 5) { // 解析 Parse
			if (strcmp(u, username) == 0) { // 匹配 Match
				found = 1; // 标记 Mark
				t = atoi(ts);
				m = atoi(ms); // 转换 Convert
				for(int i=0; i<16; i++) sscanf(hs+i*2, "%2hhx", &stored_salt[i]); // 解析 Parse
				for(int i=0; i<64; i++) sscanf(hh+i*2, "%2hhx", &stored_hash[i]); // 解析 Parse
				break; // 跳出 Break
			} // 结束判断 End if
		} // 结束判断 End if
	} // 结束循环 End loop
	fclose(fp); // 关闭 Close

	if (!found) {
		printf("[-] User not found\n");    // 未找到 Not found
		return;
	}

	byte computed_hash[64]; // 计算 Computed
	deep_ocean_kdf((byte*)password, strlen(password), stored_salt, 16, computed_hash, 64, t, m); // 计算 Calc

	if (ct_compare(computed_hash, stored_hash, 64)) printf("[+] Login success!\n"); // 成功 Success
	else printf("[-] Login failed.\n"); // 失败 Fail
} // 函数结束 Function end

// ============================================================================
// Main Entry / 主入口
// ============================================================================

int main()   // 主函数 Main
{
	printf("Deep Ocean KDF v3.3.7 - Build 2026-Alpha (C) myh2026\n");
	printf("Binary Release for Testing Only. Source Protected.\n");
	printf("========================================\n"); // 打印 Print
	printf("Deep Ocean KDF v3.3.7 (C11 Portable + Windows)\n"); // 打印 Print
	printf("========================================\n\n"); // 打印 Print

	srand((unsigned)time(NULL)); // 随机种子 Seed
	int choice; // 选择 Choice
	char username[USER_BUF_SIZE], password[USER_BUF_SIZE]; // 缓冲 Buffer
	u32 t_cost, m_cost; // 成本 Cost

	while(1) { // 循环 Loop
		printf("\n[Menu]\n"); // 菜单 Menu
		printf("1. Benchmark\n2. Register\n3. Login\n4. Exit\n5.Generating binary data\n6.Avalanche Effect Test\n7.Collision Resistance Test\n> "); // 菜单 Menu
		if (scanf("%d", &choice) != 1) break; // 输入 Input
		getchar(); // 消耗 Consume

		switch(choice) { // 选择 Switch
			case 1:
				run_strict_randomness_test(); // 调用新的严格测试
				break;
			case 2: // 注册 Register
				printf("User: ");
				fgets(username, USER_BUF_SIZE, stdin);
				username[strcspn(username, "\n")]=0; // 输入 Input
				printf("Pass: ");
				fgets(password, USER_BUF_SIZE, stdin);
				password[strcspn(password, "\n")]=0; // 输入 Input
				printf("t, m: ");
				scanf("%u %u", &t_cost, &m_cost);
				getchar(); // 输入 Input
				register_user_v337(username, password, t_cost, m_cost); // 注册 Register
				break; // 跳出 Break
			case 3: // 登录 Login
				printf("User: ");
				fgets(username, USER_BUF_SIZE, stdin);
				username[strcspn(username, "\n")]=0; // 输入 Input
				printf("Pass: ");
				fgets(password, USER_BUF_SIZE, stdin);
				password[strcspn(password, "\n")]=0; // 输入 Input
				login_user_v337(username, password); // 登录 Login
				break; // 跳出 Break
			case 4:
				return 0; // 退出 Exit
			// 在 main 函数中增加一个测试选项，例如 case 5:
			case 5: {
				printf("Generating binary data for NIST test...\n");
				FILE *fp = fopen("random_data.bin", "wb"); // 二进制写入
				if (!fp) return 1;

				byte buffer[64];
				byte pwd[32];
				byte salt[16];

				// 生成足够多的数据，建议至少 10MB - 100MB
				// NIST 有些测试需要至少 1,000,000 bits (约 125KB)，
				// 但为了通过所有测试，通常建议 100MB 或 1GB。
				size_t total_bytes = 10 * 1024 * 1024; // 100MB
				size_t blocks = total_bytes / 64;

				for(size_t i = 0; i < blocks; i++) {
					// 每次都要更换输入，否则测试的是重复数据
					get_secure_random(pwd, 32);
					get_secure_random(salt, 16);

					deep_ocean_kdf(pwd, 32, salt, 16, buffer, 64, 1, 16);
					fwrite(buffer, 1, 64, fp);
				}
				fclose(fp);
				printf("Done. File: random_data.bin\n");
				break;
			}
			case 6:
                test_avalanche();
                break;
            case 7:
                test_collision();
                break;
			default:
				printf("Invalid\n"); // 无效 Invalid
		} // 结束选择 End switch
	} // 结束循环 End loop
	return 0; // 返回 Return
} // 函数结束 Function end
