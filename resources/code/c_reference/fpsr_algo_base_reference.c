// SPDX-License-Identifier: Apache-2.0 — See LICENSE for full terms
// Created by Patrick Woo, 2025.
// This file is part of the FPS-R (Frame-Persistent Stateless Randomisation) project.
// https://github.com/patwooky/fpsr

// ⚠️ This C version of FPS-R is the canonical reference implementation.
// All language bindings and variants should conform to this behavior.
// Do not alter without updating downstream bindings or reference docs.

/**
 * @file fpsr_algorithms.c
 * @brief Portable C implementation of FPS-R algorithms: 
 * Stacked Modulo (SM), Toggled Modulo (TM), Quantised Switching (QS), and Bitwise Decode (BD).
 * @details This file contains four stateless, Frame-Persistent Stateless Randomisation algorithms.
 * It uses a custom portable_rand() function to ensure deterministic and
 * consistent results across any platform.
 */
 
// Online C compiler to run C program online
// Feel free to run this code and test it yourself
// with any online C compiler.
// https://www.programiz.com/c-programming/online-compiler/
#include <stdio.h>
#include <math.h> // For sin(), floor(), ceil(), log2()
// Add fixed-width integer headers for deterministic 64-bit math on all platforms.
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h> // For malloc(), free()
#include <string.h> // For strcmp(), memset()
#if defined(_MSC_VER)
#include <malloc.h> // For _alloca
#define alloca _alloca
#elif defined(__GNUC__) || defined(__clang__)
#include <alloca.h> // For alloca
#endif

/******************************************************************************/
/* Universal Core Math & Deterministic PRNG Helpers                           */
/******************************************************************************/

// SplitMix64: simple, robust 64-bit mixer using well-defined uint64_t wraparound.
// Produces identical bit patterns across platforms/compilers. Suitable for hashing
// integer seeds into pseudo-random 64-bit values.
static inline uint64_t splitmix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x ^= (x >> 31);
    return x;
}

// Map a uint64_t to a double in [0,1) by taking the top 53 bits (double mantissa width).
// Using the identical bit-extraction and scale factor (2^-53) in Python ensures that
// both languages produce the exact same floating value for the same 64-bit seed.
static inline double portable_rand_u64(uint64_t seed) {
    uint64_t r = splitmix64(seed);
    return (double)(r >> 11) * (1.0 / 9007199254740992.0); // 2^53
}

/**
 * A simple, portable pseudo-random number generator.
 * @brief Back-compat wrapper: generates a deterministic float in [0, 1] from an integer seed.
 * @details This now forwards to the 64-bit deterministic PRNG above to guarantee parity with Python.
 * @param seed An integer used to generate the random number.
 * @return A pseudo-random float between 0.0 and 1.0.
 */
static inline float portable_rand(int seed) {
    // Converts the given seed to a 64-bit unsigned integer, generates a pseudo-random number using portable_rand_u64,
    // and casts the result to a float for return.
    // Keep seeding strictly in integer domain; cast via int64_t to preserve sign.
    return (float)portable_rand_u64((uint64_t)(int64_t)seed);
}

// Floor-based modulo that matches Python's semantics for negative inputs.
// C's a % m truncates toward zero; Python's a % m is always in [0, m-1] for m>0.
// By normalizing remainders this way, all alignments and toggles match Python exactly.
static inline int64_t i64_floor_mod(int64_t a, int64_t m) {
    // assume m > 0
    int64_t r = a % m;
    if (r < 0) r += m;
    return r;
}

// Align-down to the nearest multiple of m using floor-mod semantics.
// This mirrors Python's a - (a % m) even when a is negative, guaranteeing parity
// between C and Python for all frame-alignment logic.
static inline int64_t i64_align_down(int64_t a, int64_t m) {
    return a - i64_floor_mod(a, m);
}


// Global constant for 2*PI (double precision)
#define TWO_PI 6.28318530718


/******************************************************************************/
/* FPS-R: Stacked Modulo (SM)                                                 */
/******************************************************************************/

/**
 * @brief Generates a persistent random value that holds for a calculated duration.
 * @details This function uses a two-step process. First, it determines a random
 * "hold duration". Second, it generates a stable integer for that duration,
 * which is then used as a seed to produce the final, held random value.
 *
 * int64_t frame: The current frame or time input coordinate.
 * int64_t holdMin: The minimum duration (in frames) for a value to hold.
 * int64_t holdMax: The maximum duration (in frames) for a value to hold.
 * int64_t macroPeriod: The fixed sampling interval at which a new hold duration is calculated.
 * int64_t macroPeriodOffset: An offset for the duration calculation to shift the sampling phase.
 * int64_t holdOffset: An offset for the plateau calculation to shift the held coordinate phase.
 * int64_t valueSeedOffset: An offset for the hashing seed to decorrelate output values.
 * int finalRandSwitch: A flag that can turn off the final randomisation step.
 *
 * @return 
 * when finalRandSwitch is 0: An integer value representing the currently held frame state.
 * when finalRandSwitch is 1: A float value between 0.0 and 1.0 that remains constant for the held duration.
 */
double fpsr_sm_base(
    int64_t frame, int64_t holdMin, int64_t holdMax,
    int64_t macroPeriod, int64_t macroPeriodOffset, int64_t holdOffset,
    int64_t valueSeedOffset, int finalRandSwitch)
{
    // --- 1. Calculate the random hold duration ---
    if (macroPeriod < 1) { macroPeriod = 1; } // Prevent division by zero.

    // Use floor-based modulo to match Python for negative frames.
    // Seed stays in integer domain for reproducibility.
    int64_t sampleAnchor = (macroPeriodOffset + frame) - i64_floor_mod(frame, macroPeriod);

    // Deterministic PRNG over 64-bit integer seed; result is double in [0,1].
    double randForDuration = portable_rand_u64((uint64_t)sampleAnchor);

    // Compute duration with explicit integer clamping: 
    // floor only the dynamic delta, keeping holdMin in int64 space.
    int64_t holdDuration = (int64_t)floor((double)holdMin + randForDuration * (double)(holdMax - holdMin));
    if (holdDuration < 1) { holdDuration = 1; } // Prevent division by zero.

    // --- 2. Generate the stable integer "state" for the hold period ---
    // Align down using floor-mod semantics for negative inputs.
    int64_t heldIntegerState = i64_align_down((holdOffset + frame), holdDuration);

    // --- 3. Use the stable state as a seed for the final random value ---
    // Keep all seed math in 64-bit integer space; rely on uint64 wraparound (well-defined).
    double fpsrOutput = 0.0;
    if (finalRandSwitch) {
        // The heldIntegerState is already the unique identifier for this hold segment.
        // We pass it directly to the SplitMix64 hasher without needing an additional multiplier.
        uint64_t seed = (uint64_t)heldIntegerState + (uint64_t)valueSeedOffset;
        fpsrOutput = portable_rand_u64(seed);
    } else {
        // Return the active stream value directly as a double (cast by caller if needed).
        fpsrOutput = (double)heldIntegerState; 
    }
    return fpsrOutput;
}

/******************************************************************************/
/* FPS-R: Toggled Modulo (TM)                                                 */
/******************************************************************************/

/**
 * @brief Generates a persistent value that holds for a rhythmically toggled duration.
 * @details This function uses a deterministic switch to toggle the hold duration
 * between two fixed periods. This creates a predictable, rhythmic, or mechanical
 * "move-and-hold" pattern, as opposed to the organic randomness of SM.
 *
 * int64_t frame: The current frame or time input.
 * int64_t periodA: The first hold duration (in frames).
 * int64_t periodB: The second hold duration (in frames).
 * int64_t macroPeriod: The fixed interval at which the hold duration is toggled between periodA and periodB.
 * int64_t macroPeriodOffset: An offset for the toggle clock to de-sync it from the main clock.
 * int64_t periodAOffset: An offset for the held plateau phase during period A.
 * int64_t periodBOffset: An offset for the held plateau phase during period B.
 * int64_t valueSeedOffset: An offset for the hashing seed to decorrelate output values.
 * int finalRandSwitch: A flag that can turn off the final randomisation step.
 * 
 * @return 
 * when finalRandSwitch is 0: An integer value representing the currently held frame state.
 * when finalRandSwitch is 1: A float value between 0.0 and 1.0 that holds for the toggled duration.
 */
double fpsr_tm_base(
    int64_t frame, int64_t periodA, int64_t periodB,
    int64_t macroPeriod, int64_t macroPeriodOffset,
    int64_t periodAOffset, int64_t periodBOffset,
    int64_t valueSeedOffset, int finalRandSwitch)
{
    // --- 1. Determine the hold duration by toggling between two periods ---
    if (macroPeriod < 1) { macroPeriod = 1; } // Prevent division by zero.

    // The switch clock is offset by macroPeriodOffset to de-correlate it from the main frame.
    int64_t switchFrame = macroPeriodOffset + frame;
    
    // Use floor-based modulo for cross-language consistency.
    int64_t r = i64_floor_mod(switchFrame, macroPeriod);

    // Toggle threshold at exactly half the period using integer math.
    // Equivalent to: (r < 0.5 * macroPeriod) without floating-point rounding.
    int isPeriodA = (2 * r < macroPeriod);
    int64_t holdDuration = isPeriodA ? periodA : periodB;
    int64_t holdOffset   = isPeriodA ? periodAOffset : periodBOffset;

    if (holdDuration < 1) { holdDuration = 1; } // Prevent division by zero.

    // --- 2. Generate the stable integer "state" for the hold period ---
    // The hold clock is offset by its state-dependent phase offset to create unique output sequences.
    int64_t outerClockFrame = holdOffset + frame;
    int64_t heldIntegerState = i64_align_down(outerClockFrame, holdDuration);

    // --- 3. Use the stable state as a seed for the final random value (or bypass) ---
    double fpsrOutput;
    if (finalRandSwitch) {
        // The heldIntegerState is the unique identifier for the hold segment.
        // Pass it directly to the SplitMix64 hasher for a well-distributed random value.
        uint64_t seed = (uint64_t)heldIntegerState + (uint64_t)valueSeedOffset;
        fpsrOutput = portable_rand_u64(seed);
    } else {
        // Return the raw integer state directly.
        fpsrOutput = (double)heldIntegerState; 
    }
    return fpsrOutput;
}

/******************************************************************************/
/* FPS-R: Quantised Switching (QS)                                            */
/******************************************************************************/

// --- QS Data Structures & Default Tables ---

// C Sine Lookup Table:
// Auto-generated 1024-point sine lookup table
// Maps normalized phase [0.0, 1.0) to [0.0, 1.0] (unipolar)
static const double fpsr_sine_lut_1024[1024] = {
    0.5000000000000000, 0.5030679423245772, 0.5061357691428600, 0.5092033649529024, 0.5122706142614561,
    0.5153374015883183, 0.5184036114706794, 0.5214691284674704, 0.5245338371637090, 0.5275976221748450,
    0.5306603681511043, 0.5337219597818320, 0.5367822817998337, 0.5398412189857150, 0.5428986561722200,
    0.5459544782485664, 0.5490085701647803, 0.5520608169360273, 0.5551111036469415, 0.5581593154559523,
    0.5612053375996081, 0.5642490553968966, 0.5672903542535631, 0.5703291196664246, 0.5733652372276808,
    0.5763985926292217, 0.5794290716669307, 0.5824565602449849, 0.5854809443801506, 0.5885021102060743,
    0.5915199439775705, 0.5945343320749031, 0.5975451610080641, 0.6005523174210460, 0.6035556880961093,
    0.6065551599580457, 0.6095506200784349, 0.6125419556798964, 0.6155290541403355, 0.6185118029971836,
    0.6214900899516319, 0.6244638028728601, 0.6274328298022573, 0.6303970589576378, 0.6333563787374492,
    0.6363106777249745, 0.6392598446925265, 0.6422037686056359, 0.6451423386272311, 0.6480754441218119,
    0.6510029746596140, 0.6539248200207675, 0.6568408701994457, 0.6597510154080078, 0.6626551460811314,
    0.6655531528799382, 0.6684449266961100, 0.6713303586559972, 0.6742093401247173, 0.6770817627102452,
    0.6799475182674941, 0.6828064989023870, 0.6856585969759188, 0.6885037051082091, 0.6913417161825449,
    0.6941725233494132, 0.6969960200305241, 0.6998120999228234, 0.7026206570024949, 0.7054215855289520,
    0.7082147800488185, 0.7110001353998998, 0.7137775467151410, 0.7165469094265760, 0.7193081192692639,
    0.7220610722852145, 0.7248056648273032, 0.7275417935631719, 0.7302693554791200, 0.7329882478839831,
    0.7356983684129988, 0.7383996150316611, 0.7410918860395613, 0.7437750800742180, 0.7464490961148920,
    0.7491138334863909, 0.7517691918628588, 0.7544150712715535, 0.7570513720966108, 0.7596779950827948,
    0.7622948413392345, 0.7649018123431472, 0.7674988099435486, 0.7700857363649465, 0.7726624942110232,
    0.7752289864683024, 0.7777851165098011, 0.7803307880986681, 0.7828659053918066, 0.7853903729434837,
    0.7879040957089227, 0.7904069790478823, 0.7928989287282194, 0.7953798509294371, 0.7978496522462166,
    0.8003082396919345, 0.8027555207021628, 0.8051914031381547, 0.8076157952903134, 0.8100286058816446,
    0.8124297440711932, 0.8148191194574634, 0.8171966420818227, 0.8195622224318879, 0.8219157714448957,
    0.8242572005110562, 0.8265864214768883, 0.8289033466485394, 0.8312078887950859, 0.8334999611518188,
    0.8357794774235092, 0.8380463517876580, 0.8403004988977265, 0.8425418338863502, 0.8447702723685334,
    0.8469857304448269, 0.8491881247044863, 0.8513773722286126, 0.8535533905932737, 0.8557160978726082,
    0.8578654126419093, 0.8600012539806908, 0.8621235414757334, 0.8642321952241125, 0.8663271358362064,
    0.8684082844386849, 0.8704755626774796, 0.8725288927207330, 0.8745681972617296, 0.8765933995218063,
    0.8786044232532423, 0.8806011927421309, 0.8825836328112295, 0.8845516688227898, 0.8865052266813684,
    0.8884442328366162, 0.8903686142860472, 0.8922782985777876, 0.8941732138133032, 0.8960532886501061,
    0.8979184523044417, 0.8997686345539525, 0.9016037657403224, 0.9034237767718996, 0.9052285991262974,
    0.9070181648529742, 0.9087924065757919, 0.9105512574955523, 0.9122946513925126, 0.9140225226288778,
    0.9157348061512727, 0.9174314374931900, 0.9191123527774190, 0.9207774887184492, 0.9224267826248536,
    0.9240601724016486, 0.9256775965526326, 0.9272789941827002, 0.9288643050001361, 0.9304334693188836,
    0.9319864280607933, 0.9335231227578463, 0.9350434955543556, 0.9365474892091450, 0.9380350470977032,
    0.9395061132143168, 0.9409606321741775, 0.9423985492154690, 0.9438198102014270, 0.9452243616223790,
    0.9466121505977576, 0.9479831248780926, 0.9493372328469769, 0.9506744235230110, 0.9519946465617217,
    0.9532978522574577, 0.9545839915452612, 0.9558530160027150, 0.9571048778517653, 0.9583395299605213,
    0.9595569258450289, 0.9607570196710209, 0.9619397662556434, 0.9631051210691557, 0.9642530402366079,
    0.9653834805394919, 0.9664963994173694, 0.9675917549694737, 0.9686695059562875, 0.9697296118010950,
    0.9707720325915103, 0.9717967290809801, 0.9728036626902606, 0.9737927955088705, 0.9747640902965183,
    0.9757175104845042, 0.9766530201770969, 0.9775705841528853, 0.9784701678661045, 0.9793517374479358,
    0.9802152597077829, 0.9810607021345208, 0.9818880328977200, 0.9826972208488447, 0.9834882355224260,
    0.9842610471372086, 0.9850156265972720, 0.9857519454931258, 0.9864699761027800, 0.9871696913927879,
    0.9878510650192642, 0.9885140713288771, 0.9891586853598138, 0.9897848828427203, 0.9903926402016152,
    0.9909819345547777, 0.9915527437156082, 0.9921050461934645, 0.9926388211944706, 0.9931540486222994,
    0.9936507090789293, 0.9941287838653747, 0.9945882549823906, 0.9950291051311486, 0.9954513177138899,
    0.9958548768345498, 0.9962397672993550, 0.9966059746173972, 0.9969534850011781, 0.9972822853671277,
    0.9975923633360984, 0.9978837072338299, 0.9981563060913889, 0.9984101496455828, 0.9986452283393451,
    0.9988615333220958, 0.9990590564500745, 0.9992377902866474, 0.9993977281025862, 0.9995388638763227,
    0.9996611922941747, 0.9997647087505466, 0.9998494093481021, 0.9999152908979116, 0.9999623509195723,
    0.9999905876413006, 1.0000000000000000, 0.9999905876413006, 0.9999623509195723, 0.9999152908979116,
    0.9998494093481021, 0.9997647087505466, 0.9996611922941747, 0.9995388638763227, 0.9993977281025862,
    0.9992377902866474, 0.9990590564500745, 0.9988615333220958, 0.9986452283393451, 0.9984101496455828,
    0.9981563060913889, 0.9978837072338299, 0.9975923633360985, 0.9972822853671277, 0.9969534850011781,
    0.9966059746173972, 0.9962397672993550, 0.9958548768345498, 0.9954513177138899, 0.9950291051311486,
    0.9945882549823906, 0.9941287838653747, 0.9936507090789293, 0.9931540486222994, 0.9926388211944706,
    0.9921050461934645, 0.9915527437156082, 0.9909819345547777, 0.9903926402016152, 0.9897848828427203,
    0.9891586853598138, 0.9885140713288771, 0.9878510650192642, 0.9871696913927879, 0.9864699761027801,
    0.9857519454931258, 0.9850156265972720, 0.9842610471372086, 0.9834882355224260, 0.9826972208488447,
    0.9818880328977200, 0.9810607021345208, 0.9802152597077829, 0.9793517374479358, 0.9784701678661045,
    0.9775705841528853, 0.9766530201770969, 0.9757175104845042, 0.9747640902965183, 0.9737927955088705,
    0.9728036626902608, 0.9717967290809801, 0.9707720325915103, 0.9697296118010950, 0.9686695059562875,
    0.9675917549694738, 0.9664963994173694, 0.9653834805394919, 0.9642530402366079, 0.9631051210691557,
    0.9619397662556434, 0.9607570196710210, 0.9595569258450289, 0.9583395299605213, 0.9571048778517653,
    0.9558530160027150, 0.9545839915452612, 0.9532978522574577, 0.9519946465617217, 0.9506744235230110,
    0.9493372328469769, 0.9479831248780926, 0.9466121505977576, 0.9452243616223790, 0.9438198102014270,
    0.9423985492154690, 0.9409606321741775, 0.9395061132143168, 0.9380350470977032, 0.9365474892091451,
    0.9350434955543557, 0.9335231227578464, 0.9319864280607935, 0.9304334693188836, 0.9288643050001361,
    0.9272789941827002, 0.9256775965526326, 0.9240601724016486, 0.9224267826248536, 0.9207774887184492,
    0.9191123527774191, 0.9174314374931900, 0.9157348061512727, 0.9140225226288778, 0.9122946513925125,
    0.9105512574955523, 0.9087924065757919, 0.9070181648529743, 0.9052285991262974, 0.9034237767718998,
    0.9016037657403224, 0.8997686345539526, 0.8979184523044418, 0.8960532886501061, 0.8941732138133032,
    0.8922782985777875, 0.8903686142860473, 0.8884442328366162, 0.8865052266813686, 0.8845516688227898,
    0.8825836328112295, 0.8806011927421309, 0.8786044232532424, 0.8765933995218063, 0.8745681972617296,
    0.8725288927207331, 0.8704755626774795, 0.8684082844386850, 0.8663271358362064, 0.8642321952241127,
    0.8621235414757334, 0.8600012539806909, 0.8578654126419094, 0.8557160978726084, 0.8535533905932737,
    0.8513773722286126, 0.8491881247044865, 0.8469857304448269, 0.8447702723685335, 0.8425418338863502,
    0.8403004988977266, 0.8380463517876580, 0.8357794774235092, 0.8334999611518188, 0.8312078887950860,
    0.8289033466485394, 0.8265864214768883, 0.8242572005110562, 0.8219157714448957, 0.8195622224318879,
    0.8171966420818227, 0.8148191194574637, 0.8124297440711932, 0.8100286058816447, 0.8076157952903135,
    0.8051914031381548, 0.8027555207021628, 0.8003082396919344, 0.7978496522462167, 0.7953798509294371,
    0.7928989287282195, 0.7904069790478823, 0.7879040957089227, 0.7853903729434837, 0.7828659053918068,
    0.7803307880986681, 0.7777851165098011, 0.7752289864683024, 0.7726624942110232, 0.7700857363649465,
    0.7674988099435486, 0.7649018123431475, 0.7622948413392345, 0.7596779950827949, 0.7570513720966109,
    0.7544150712715536, 0.7517691918628588, 0.7491138334863909, 0.7464490961148921, 0.7437750800742180,
    0.7410918860395614, 0.7383996150316611, 0.7356983684129990, 0.7329882478839831, 0.7302693554791201,
    0.7275417935631719, 0.7248056648273035, 0.7220610722852147, 0.7193081192692637, 0.7165469094265761,
    0.7137775467151410, 0.7110001353998999, 0.7082147800488185, 0.7054215855289521, 0.7026206570024950,
    0.6998120999228236, 0.6969960200305241, 0.6941725233494133, 0.6913417161825449, 0.6885037051082090,
    0.6856585969759188, 0.6828064989023869, 0.6799475182674941, 0.6770817627102452, 0.6742093401247173,
    0.6713303586559972, 0.6684449266961101, 0.6655531528799382, 0.6626551460811316, 0.6597510154080080,
    0.6568408701994457, 0.6539248200207675, 0.6510029746596140, 0.6480754441218119, 0.6451423386272312,
    0.6422037686056361, 0.6392598446925266, 0.6363106777249746, 0.6333563787374492, 0.6303970589576380,
    0.6274328298022573, 0.6244638028728601, 0.6214900899516320, 0.6185118029971836, 0.6155290541403357,
    0.6125419556798964, 0.6095506200784351, 0.6065551599580457, 0.6035556880961094, 0.6005523174210460,
    0.5975451610080643, 0.5945343320749031, 0.5915199439775705, 0.5885021102060745, 0.5854809443801506,
    0.5824565602449850, 0.5794290716669307, 0.5763985926292219, 0.5733652372276810, 0.5703291196664247,
    0.5672903542535631, 0.5642490553968965, 0.5612053375996082, 0.5581593154559523, 0.5551111036469416,
    0.5520608169360273, 0.5490085701647804, 0.5459544782485664, 0.5428986561722201, 0.5398412189857151,
    0.5367822817998339, 0.5337219597818321, 0.5306603681511043, 0.5275976221748451, 0.5245338371637089,
    0.5214691284674705, 0.5184036114706794, 0.5153374015883184, 0.5122706142614561, 0.5092033649529025,
    0.5061357691428600, 0.5030679423245774, 0.5000000000000001, 0.4969320576754227, 0.4938642308571401,
    0.4907966350470976, 0.4877293857385440, 0.4846625984116817, 0.4815963885293207, 0.4785308715325296,
    0.4754661628362911, 0.4724023778251551, 0.4693396318488959, 0.4662780402181680, 0.4632177182001663,
    0.4601587810142850, 0.4571013438277801, 0.4540455217514338, 0.4509914298352197, 0.4479391830639728,
    0.4448888963530585, 0.4418406845440478, 0.4387946624003919, 0.4357509446031036, 0.4327096457464370,
    0.4296708803335754, 0.4266347627723192, 0.4236014073707783, 0.4205709283330694, 0.4175434397550151,
    0.4145190556198495, 0.4114978897939257, 0.4084800560224296, 0.4054656679250970, 0.4024548389919358,
    0.3994476825789541, 0.3964443119038907, 0.3934448400419544, 0.3904493799215651, 0.3874580443201037,
    0.3844709458596645, 0.3814881970028166, 0.3785099100483681, 0.3755361971271400, 0.3725671701977428,
    0.3696029410423622, 0.3666436212625509, 0.3636893222750255, 0.3607401553074736, 0.3577962313943641,
    0.3548576613727690, 0.3519245558781881, 0.3489970253403861, 0.3460751799792326, 0.3431591298005544,
    0.3402489845919922, 0.3373448539188685, 0.3344468471200619, 0.3315550733038899, 0.3286696413440029,
    0.3257906598752827, 0.3229182372897549, 0.3200524817325059, 0.3171935010976132, 0.3143414030240813,
    0.3114962948917910, 0.3086582838174552, 0.3058274766505868, 0.3030039799694760, 0.3001879000771766,
    0.2973793429975051, 0.2945784144710480, 0.2917852199511816, 0.2889998646001002, 0.2862224532848591,
    0.2834530905734240, 0.2806918807307364, 0.2779389277147855, 0.2751943351726966, 0.2724582064368282,
    0.2697306445208800, 0.2670117521160170, 0.2643016315870012, 0.2616003849683390, 0.2589081139604387,
    0.2562249199257822, 0.2535509038851080, 0.2508861665136092, 0.2482308081371413, 0.2455849287284464,
    0.2429486279033892, 0.2403220049172052, 0.2377051586607656, 0.2350981876568527, 0.2325011900564515,
    0.2299142636350536, 0.2273375057889769, 0.2247710135316976, 0.2222148834901990, 0.2196692119013320,
    0.2171340946081934, 0.2146096270565164, 0.2120959042910773, 0.2095930209521178, 0.2071010712717806,
    0.2046201490705630, 0.2021503477537834, 0.1996917603080657, 0.1972444792978373, 0.1948085968618453,
    0.1923842047096866, 0.1899713941183554, 0.1875702559288069, 0.1851808805425365, 0.1828033579181774,
    0.1804377775681121, 0.1780842285551044, 0.1757427994889438, 0.1734135785231117, 0.1710966533514607,
    0.1687921112049141, 0.1665000388481813, 0.1642205225764908, 0.1619536482123421, 0.1596995011022735,
    0.1574581661136499, 0.1552297276314666, 0.1530142695551731, 0.1508118752955136, 0.1486226277713875,
    0.1464466094067263, 0.1442839021273918, 0.1421345873580908, 0.1399987460193092, 0.1378764585242666,
    0.1357678047758874, 0.1336728641637936, 0.1315917155613151, 0.1295244373225206, 0.1274711072792671,
    0.1254318027382705, 0.1234066004781938, 0.1213955767467579, 0.1193988072578690, 0.1174163671887705,
    0.1154483311772103, 0.1134947733186317, 0.1115557671633837, 0.1096313857139528, 0.1077217014222125,
    0.1058267861866971, 0.1039467113498938, 0.1020815476955583, 0.1002313654460476, 0.0983962342596775,
    0.0965762232281004, 0.0947714008737027, 0.0929818351470260, 0.0912075934242081, 0.0894487425044477,
    0.0877053486074875, 0.0859774773711223, 0.0842651938487274, 0.0825685625068101, 0.0808876472225811,
    0.0792225112815507, 0.0775732173751464, 0.0759398275983514, 0.0743224034473676, 0.0727210058172997,
    0.0711356949998640, 0.0695665306811165, 0.0680135719392068, 0.0664768772421537, 0.0649565044456443,
    0.0634525107908551, 0.0619649529022966, 0.0604938867856833, 0.0590393678258225, 0.0576014507845312,
    0.0561801897985730, 0.0547756383776211, 0.0533878494022424, 0.0520168751219076, 0.0506627671530231,
    0.0493255764769890, 0.0480053534382784, 0.0467021477425423, 0.0454160084547388, 0.0441469839972851,
    0.0428951221482348, 0.0416604700394786, 0.0404430741549712, 0.0392429803289791, 0.0380602337443567,
    0.0368948789308443, 0.0357469597633923, 0.0346165194605082, 0.0335036005826305, 0.0324082450305262,
    0.0313304940437126, 0.0302703881989052, 0.0292279674084896, 0.0282032709190199, 0.0271963373097394,
    0.0262072044911294, 0.0252359097034817, 0.0242824895154958, 0.0233469798229032, 0.0224294158471146,
    0.0215298321338956, 0.0206482625520643, 0.0197847402922172, 0.0189392978654792, 0.0181119671022801,
    0.0173027791511554, 0.0165117644775739, 0.0157389528627914, 0.0149843734027280, 0.0142480545068742,
    0.0135300238972199, 0.0128303086072121, 0.0121489349807358, 0.0114859286711229, 0.0108413146401862,
    0.0102151171572797, 0.0096073597983848, 0.0090180654452223, 0.0084472562843919, 0.0078949538065355,
    0.0073611788055294, 0.0068459513777007, 0.0063492909210708, 0.0058712161346253, 0.0054117450176095,
    0.0049708948688514, 0.0045486822861100, 0.0041451231654502, 0.0037602327006450, 0.0033940253826027,
    0.0030465149988220, 0.0027177146328723, 0.0024076366639015, 0.0021162927661701, 0.0018436939086110,
    0.0015898503544172, 0.0013547716606549, 0.0011384666779042, 0.0009409435499254, 0.0007622097133526,
    0.0006022718974138, 0.0004611361236773, 0.0003388077058253, 0.0002352912494534, 0.0001505906518979,
    0.0000847091020883, 0.0000376490804277, 0.0000094123586994, 0.0000000000000000, 0.0000094123586994,
    0.0000376490804277, 0.0000847091020883, 0.0001505906518979, 0.0002352912494534, 0.0003388077058252,
    0.0004611361236773, 0.0006022718974138, 0.0007622097133526, 0.0009409435499254, 0.0011384666779042,
    0.0013547716606549, 0.0015898503544172, 0.0018436939086110, 0.0021162927661701, 0.0024076366639015,
    0.0027177146328723, 0.0030465149988220, 0.0033940253826027, 0.0037602327006450, 0.0041451231654502,
    0.0045486822861100, 0.0049708948688514, 0.0054117450176095, 0.0058712161346253, 0.0063492909210708,
    0.0068459513777006, 0.0073611788055294, 0.0078949538065354, 0.0084472562843918, 0.0090180654452223,
    0.0096073597983848, 0.0102151171572797, 0.0108413146401861, 0.0114859286711229, 0.0121489349807357,
    0.0128303086072120, 0.0135300238972199, 0.0142480545068741, 0.0149843734027280, 0.0157389528627913,
    0.0165117644775739, 0.0173027791511553, 0.0181119671022800, 0.0189392978654792, 0.0197847402922171,
    0.0206482625520642, 0.0215298321338955, 0.0224294158471146, 0.0233469798229031, 0.0242824895154958,
    0.0252359097034816, 0.0262072044911293, 0.0271963373097394, 0.0282032709190198, 0.0292279674084895,
    0.0302703881989051, 0.0313304940437125, 0.0324082450305261, 0.0335036005826305, 0.0346165194605081,
    0.0357469597633922, 0.0368948789308443, 0.0380602337443567, 0.0392429803289790, 0.0404430741549711,
    0.0416604700394786, 0.0428951221482347, 0.0441469839972851, 0.0454160084547388, 0.0467021477425422,
    0.0480053534382783, 0.0493255764769889, 0.0506627671530230, 0.0520168751219075, 0.0533878494022423,
    0.0547756383776210, 0.0561801897985729, 0.0576014507845312, 0.0590393678258225, 0.0604938867856832,
    0.0619649529022965, 0.0634525107908550, 0.0649565044456443, 0.0664768772421536, 0.0680135719392067,
    0.0695665306811163, 0.0711356949998639, 0.0727210058172996, 0.0743224034473675, 0.0759398275983513,
    0.0775732173751464, 0.0792225112815506, 0.0808876472225810, 0.0825685625068099, 0.0842651938487273,
    0.0859774773711222, 0.0877053486074874, 0.0894487425044476, 0.0912075934242080, 0.0929818351470258,
    0.0947714008737026, 0.0965762232281003, 0.0983962342596774, 0.1002313654460475, 0.1020815476955582,
    0.1039467113498937, 0.1058267861866969, 0.1077217014222124, 0.1096313857139526, 0.1115557671633836,
    0.1134947733186316, 0.1154483311772102, 0.1174163671887704, 0.1193988072578689, 0.1213955767467577,
    0.1234066004781937, 0.1254318027382702, 0.1274711072792671, 0.1295244373225204, 0.1315917155613149,
    0.1336728641637934, 0.1357678047758875, 0.1378764585242665, 0.1399987460193091, 0.1421345873580905,
    0.1442839021273918, 0.1464466094067262, 0.1486226277713872, 0.1508118752955137, 0.1530142695551730,
    0.1552297276314664, 0.1574581661136496, 0.1596995011022735, 0.1619536482123420, 0.1642205225764907,
    0.1665000388481810, 0.1687921112049141, 0.1710966533514606, 0.1734135785231115, 0.1757427994889438,
    0.1780842285551043, 0.1804377775681120, 0.1828033579181770, 0.1851808805425365, 0.1875702559288068,
    0.1899713941183553, 0.1923842047096863, 0.1948085968618453, 0.1972444792978372, 0.1996917603080653,
    0.2021503477537834, 0.2046201490705629, 0.2071010712717805, 0.2095930209521175, 0.2120959042910774,
    0.2146096270565163, 0.2171340946081932, 0.2196692119013317, 0.2222148834901989, 0.2247710135316975,
    0.2273375057889766, 0.2299142636350536, 0.2325011900564514, 0.2350981876568525, 0.2377051586607653,
    0.2403220049172052, 0.2429486279033891, 0.2455849287284463, 0.2482308081371409, 0.2508861665136091,
    0.2535509038851079, 0.2562249199257818, 0.2589081139604387, 0.2616003849683389, 0.2643016315870010,
    0.2670117521160167, 0.2697306445208800, 0.2724582064368280, 0.2751943351726965, 0.2779389277147851,
    0.2806918807307361, 0.2834530905734239, 0.2862224532848587, 0.2889998646001002, 0.2917852199511813,
    0.2945784144710479, 0.2973793429975048, 0.3001879000771766, 0.3030039799694759, 0.3058274766505866,
    0.3086582838174548, 0.3114962948917909, 0.3143414030240811, 0.3171935010976128, 0.3200524817325060,
    0.3229182372897548, 0.3257906598752826, 0.3286696413440026, 0.3315550733038900, 0.3344468471200617,
    0.3373448539188683, 0.3402489845919923, 0.3431591298005542, 0.3460751799792324, 0.3489970253403857,
    0.3519245558781882, 0.3548576613727688, 0.3577962313943639, 0.3607401553074732, 0.3636893222750255,
    0.3666436212625507, 0.3696029410423620, 0.3725671701977428, 0.3755361971271399, 0.3785099100483679,
    0.3814881970028161, 0.3844709458596645, 0.3874580443201035, 0.3904493799215649, 0.3934448400419540,
    0.3964443119038907, 0.3994476825789539, 0.4024548389919356, 0.4054656679250970, 0.4084800560224295,
    0.4114978897939255, 0.4145190556198491, 0.4175434397550151, 0.4205709283330692, 0.4236014073707781,
    0.4266347627723188, 0.4296708803335754, 0.4327096457464368, 0.4357509446031032, 0.4387946624003920,
    0.4418406845440476, 0.4448888963530583, 0.4479391830639725, 0.4509914298352197, 0.4540455217514335,
    0.4571013438277798, 0.4601587810142846, 0.4632177182001663, 0.4662780402181679, 0.4693396318488955,
    0.4724023778251551, 0.4754661628362910, 0.4785308715325294, 0.4815963885293203, 0.4846625984116817,
    0.4877293857385438, 0.4907966350470974, 0.4938642308571397, 0.4969320576754228
};

typedef struct {
    const double* data; // Pointer to normalized [0.0, 1.0] unipolar cycle data
    int size;           // Number of elements (MUST be power-of-2)
    int mask;           // Precomputed size - 1 for bitwise modulo
} FPSR_Wavetable;

// Canonical default sine wavetable
static const FPSR_Wavetable FPSR_DEFAULT_SINE_WAVETABLE = {
    fpsr_sine_lut_1024,
    1024,
    1023
};

// ============================================================================
// Inter-Stream Operation Modes (Shared Architecture for QS and BD)
// ============================================================================
typedef enum {
    FPSR_INTER_SWITCH   = 0, // Time-Division Multiplexing: switch active stream via macroPeriod (O(1))
    FPSR_INTER_ADD_WRAP = 1, // Modulo Addition: sum all streams and wrap fractional part [0.0, 1.0)
    FPSR_INTER_AVERAGE  = 2, // Polyphonic Average: mean of all streams (normalized polyphony)
    FPSR_INTER_RING_MOD = 3, // Bipolar Ring Modulation: zero-centered 4-quadrant product (no level decay)
    FPSR_INTER_MIN      = 4, // Analog AND: minimum envelope across streams
    FPSR_INTER_MAX      = 5  // Analog OR: maximum envelope across streams
} FPSR_InterOp;

// ============================================================================
// Wavetable Stack Distribution Modes (QS Timbre Morphology)
// Controls how the default canonical sine LUT and a custom wavetable are
// assigned or blended across the N parallel streams.
// ============================================================================
typedef enum {
    FPSR_WAVE_ALL_SINE          = 0,  // Pure Sine: all streams use the default unipolar sine LUT
    FPSR_WAVE_ALL_CUSTOM        = 1,  // Pure Custom: all streams use the caller-provided custom LUT
    FPSR_WAVE_ALT_SINE_FIRST    = 2,  // Ping-Pong: even stream = Sine, odd stream = Custom
    FPSR_WAVE_ALT_CUST_FIRST    = 3,  // Ping-Pong: even stream = Custom, odd stream = Sine
    FPSR_WAVE_SPLIT_HALF        = 4,  // Harmonic Split: lower half = Sine, upper half = Custom
    FPSR_WAVE_SOLO_LEAD         = 5,  // Solo Lead: stream 0 = Custom, streams 1..N-1 = Sine
    FPSR_WAVE_MORPH_ASCEND      = 6,  // Linear Gradient Morph: stream 0 (Sine) -> stream N-1 (Custom)
    FPSR_WAVE_MORPH_DESCEND     = 7,  // Linear Gradient Morph: stream 0 (Custom) -> stream N-1 (Sine)
    FPSR_WAVE_MORPH_BELL        = 8,  // Bell-Curve Morph: Custom concentrated in center streams
    FPSR_WAVE_STOCHASTIC_COIN   = 9,  // Discrete Coin-Flip: deterministic 50/50 split via waveSeed
    FPSR_WAVE_STOCHASTIC_MORPH  = 10  // Continuous Timbre Scatter: procedural mix ratio per stream
} FPSR_WaveMode;

// ============================================================================
// CUSTOM WAVETABLE EXTENSION (Developer Drop-in Zone)
// Set FPSR_CUSTOM_LUT_SIZE to any power-of-2 (e.g. 256, 512, 1024, 2048, 4096)
// Map 1 full normalized cycle [0.0, 1.0) into the range [0.0, 1.0].
// ============================================================================
#define FPSR_CUSTOM_LUT_SIZE 1024

static const double fpsr_custom_lut[FPSR_CUSTOM_LUT_SIZE] = {
    /* Paste custom waveform points here to act as your algorithmic key */
    0.5
};

static const FPSR_Wavetable FPSR_CUSTOM_WAVETABLE = {
    fpsr_custom_lut,
    FPSR_CUSTOM_LUT_SIZE,
    FPSR_CUSTOM_LUT_SIZE - 1
};

/**
 * @brief Interpolates a value from any power-of-2 normalized wavetable [0.0, 1.0).
 * @param phase Input phase in normalized cycles [0.0, 1.0) (unbounded, supports negatives).
 * @param wt Pointer to the FPSR_Wavetable descriptor.
 * @return Interpolated value from the wavetable.
 */
static inline double fpsr_sample_wavetable(double phase, const FPSR_Wavetable* wt) {
    double norm_phase = phase - floor(phase);
    double scaled = norm_phase * (double)wt->size;
    int64_t idx1 = (int64_t)scaled;
    double frac = scaled - (double)idx1;

    int i1 = (int)(idx1 & wt->mask);
    int i2 = (int)((idx1 + 1) & wt->mask);

    return wt->data[i1] * (1.0 - frac) + wt->data[i2] * frac;
}

/**
 * @brief Resolves the discrete wavetable pointer for stream k without blending overhead.
 * @details Used when strict binary selection (Sine vs Custom) is sufficient, avoiding
 * dual-sampling interpolation. If custom_wt is NULL or unpopulated, it gracefully
 * degrades to &FPSR_DEFAULT_SINE_WAVETABLE under all conditions.
 *
 * @param k              Zero-based index of the current stream [0, streamsNumber - 1].
 * @param streamsNumber  Total number of virtual streams evaluated (must be >= 1).
 * @param wave_mode      FPSR_WaveMode enum variant determining layer assignment.
 * @param k_salt         Deterministic 64-bit hash salt for stream k (from splitmix64(k)).
 * @param waveSeed       User-provided seed controlling timbral distribution in stochastic modes.
 * @param custom_wt      Caller-supplied custom wavetable descriptor (or NULL).
 * 
 * @return Pointer to the active FPSR_Wavetable descriptor to sample for stream k.
 */
static inline const FPSR_Wavetable* fpsr_select_wavetable(
    int k,
    int streamsNumber,
    int wave_mode,
    uint64_t k_salt,
    int64_t waveSeed,
    const FPSR_Wavetable* custom_wt)
{
    if (custom_wt == NULL || custom_wt->data == NULL || custom_wt->size < 1) {
        return &FPSR_DEFAULT_SINE_WAVETABLE;
    }

    int use_custom = 0;
    switch (wave_mode) {
        case FPSR_WAVE_ALL_CUSTOM:
            use_custom = 1;
            break;
        case FPSR_WAVE_ALT_SINE_FIRST:
            use_custom = (k & 1);
            break;
        case FPSR_WAVE_ALT_CUST_FIRST:
            use_custom = !(k & 1);
            break;
        case FPSR_WAVE_SPLIT_HALF:
            use_custom = (k >= (streamsNumber / 2));
            break;
        case FPSR_WAVE_SOLO_LEAD:
            use_custom = (k == 0);
            break;
        case FPSR_WAVE_STOCHASTIC_COIN:
            use_custom = (portable_rand_u64((uint64_t)waveSeed ^ k_salt) >= 0.5);
            break;
        default: // FPSR_WAVE_ALL_SINE and gradient fallbacks
            use_custom = 0;
            break;
    }

    return use_custom ? custom_wt : &FPSR_DEFAULT_SINE_WAVETABLE;
}

/**
 * @brief Computes the normalized crossfade mix weight w_k in [0.0, 1.0] for stream k.
 * @details Evaluates continuous wavetable morphing and discrete distributions under a unified
 * mathematical model:
 *   w_k = 0.0 -> 100% Canonical Sine
 *   w_k = 1.0 -> 100% Custom Wavetable
 *   0.0 < w_k < 1.0 -> Linear crossfade: (1.0 - w_k) * sine + w_k * custom
 * 
 * If no custom wavetable is provided (has_custom_wt == 0) or mode is FPSR_WAVE_ALL_SINE,
 * it short-circuits to 0.0 instantly with zero floating-point operations.
 *
 * @param k              Zero-based index of the current stream [0, streamsNumber - 1].
 * @param streamsNumber  Total number of virtual streams evaluated (must be >= 1).
 * @param wave_mode      FPSR_WaveMode enum variant determining layer assignment.
 * @param k_salt         Deterministic 64-bit hash salt for stream k (from splitmix64(k)).
 * @param waveSeed       User-provided seed controlling timbral distribution.
 * @param has_custom_wt  Boolean flag: 1 if custom wavetable is valid and populated, 0 otherwise.
 * 
 * @return Normalized blending weight w_k in [0.0, 1.0].
 */
static inline double fpsr_calc_wave_weight(
    int k,
    int streamsNumber,
    int wave_mode,
    uint64_t k_salt,
    int64_t waveSeed,
    int has_custom_wt)
{
    // Fast path: pure sine requested or custom wavetable unavailable
    if (!has_custom_wt || wave_mode == FPSR_WAVE_ALL_SINE) {
        return 0.0;
    }

    double denom = (streamsNumber > 1) ? (double)(streamsNumber - 1) : 1.0;
    double t = (double)k / denom; // Normalized layer coordinate [0.0, 1.0]

    switch (wave_mode) {
        case FPSR_WAVE_ALL_CUSTOM:
            return 1.0;
        case FPSR_WAVE_ALT_SINE_FIRST:
            return (k & 1) ? 1.0 : 0.0;
        case FPSR_WAVE_ALT_CUST_FIRST:
            return (k & 1) ? 0.0 : 1.0;
        case FPSR_WAVE_SPLIT_HALF:
            return (k >= (streamsNumber / 2)) ? 1.0 : 0.0;
        case FPSR_WAVE_SOLO_LEAD:
            return (k == 0) ? 1.0 : 0.0;
        case FPSR_WAVE_MORPH_ASCEND:
            return t;
        case FPSR_WAVE_MORPH_DESCEND:
            return 1.0 - t;
        case FPSR_WAVE_MORPH_BELL: {
            double s = sin(t * 3.14159265358979323846);
            return s * s;
        }
        case FPSR_WAVE_STOCHASTIC_COIN:
            return (portable_rand_u64((uint64_t)waveSeed ^ k_salt) >= 0.5) ? 1.0 : 0.0;
        case FPSR_WAVE_STOCHASTIC_MORPH:
            return portable_rand_u64((uint64_t)waveSeed ^ k_salt);
        default:
            return 0.0;
    }
}

/**
 * @brief Generates a persistent pseudo-random value by quantising, switching, or compositing across N procedurally generated wave streams.
 * @details This function generalizes Quantised Switching to an arbitrary number of streams (streamsNumber >= 1).
 * It preserves complete statelesness (0 heap or stack allocations) by procedurally deriving each stream's 
 * frequency multiplier, phase offset, and quantisation duration on-the-fly using deterministic 64-bit hashing.
 * 
 * The algorithm executes in four conceptual stages:
 * 
 * 1. Stream Routing / Inter-Stream Operation (`inter_op`):
 *    - Mode 0 (FPSR_INTER_SWITCH): Time-Division Multiplexing. Timeline is partitioned into intervals
 *      of `macroPeriod` frames (shifted by `macroPeriodOffset`). An active stream index k is selected:
 *      k = floor_mod(floor((frame + macroPeriodOffset) / macroPeriod), streamsNumber).
 *      Only that single active stream is evaluated (O(1) execution time).
 *    - Modes 1-5 (Compositing Modes): Evaluates all N streams in CPU registers without array allocation,
 *      combining their quantized states:
 *        * FPSR_INTER_ADD_WRAP (1): Wavefolded modulo sum ((sum) - floor(sum)).
 *        * FPSR_INTER_AVERAGE  (2): Normalized arithmetic mean (polyphonic superposition).
 *        * FPSR_INTER_RING_MOD (3): 4-quadrant bipolar ring modulation centered at 0.5 (avoids level decay).
 *        * FPSR_INTER_MIN      (4): Analog AND / envelope intersection.
 *        * FPSR_INTER_MAX      (5): Analog OR / envelope union.
 * 
 * 2. On-the-Fly Procedural Stream Synthesis:
 *    For each evaluated stream k, its properties are synthesized directly in CPU registers via SplitMix64:
 *    - Frequency Multiplier: Sampled within [freqMultMin, freqMultMax] using `freqSeed`.
 *    - Phase Offset: Scaled by `streamsBaseOffset` plus a deterministic zero-centered jitter within [-phaseOffsetJitter, +phaseOffsetJitter] using `phaseSeed`.
 *    - Quantisation Duration: Sampled within [quantDurMin, quantDurMax] using `durSeed`.
 *    - Wavetable Weight / Selection: Determined by `wave_mode` and `waveSeed`.
 * 
 * 3. Wavetable Sampling and Plateau Quantisation:
 *    The stream's quantisation plateau seed is aligned to its derived duration (`quantDur`).
 *    A random integer quantisation level in [quantLevelMin, quantLevelMax] is evaluated for that plateau.
 *    The continuous unipolar carrier waveform is sampled from the wavetable at the derived frequency and phase,
 *    then quantized into discrete levels: floor(raw_val * levels) / levels.
 * 
 * 4. Output Decorrelation / Spatial Hashing:
 *    If `finalRandSwitch` is enabled (1), the quantised floating-point plateau is hashed via SplitMix64
 *    and decorrelated by `valueSeedOffset` to produce a uniformly distributed double in [0.0, 1.0).
 *    If disabled (0), the raw unipolar quantised step [0.0, 1.0] is returned directly.
 *
 * int64_t frame: The current frame or time input coordinate.
 * int streamsNumber: Number of parallel virtual streams to evaluate (clamped to >= 1).
 * int inter_op: Inter-stream operation (0=SWITCH, 1=ADD_WRAP, 2=AVERAGE, 3=RING_MOD, 4=MIN, 5=MAX).
 * int wave_mode: Timbre/Wavetable distribution mode (see FPSR_WaveMode enum).
 * int64_t macroPeriod: Switch interval in frames (used when inter_op == FPSR_INTER_SWITCH).
 * int64_t macroPeriodOffset: Master switch phase offset (used when inter_op == FPSR_INTER_SWITCH).
 * double baseWaveFreq: The master carrier frequency in cycles per frame (e.g. 0.01).
 * double freqMultMin: Minimum frequency multiplier for stream decorrelation.
 * double freqMultMax: Maximum frequency multiplier for stream decorrelation.
 * int64_t streamsBaseOffset: Linear phase step added per stream index (k * streamsBaseOffset).
 * int64_t phaseOffsetJitter: Maximum pseudo-random phase jitter frames added to the stream phase.
 * int64_t quantDurMin: Minimum plateau duration (in frames) for discrete step holds.
 * int64_t quantDurMax: Maximum plateau duration (in frames) for discrete step holds.
 * int quantLevelMin: Minimum number of quantization steps (clamped to >= 1).
 * int quantLevelMax: Maximum number of quantization steps (must be >= quantLevelMin).
 * int64_t freqSeed: Seed used to procedurally decorrelate stream frequency multipliers.
 * int64_t phaseSeed: Seed used to procedurally decorrelate stream phase offsets.
 * int64_t durSeed: Seed used to procedurally decorrelate stream quantization durations.
 * int64_t waveSeed: Seed used to procedurally decorrelate stream wavetable distribution in stochastic modes.
 * int64_t valueSeedOffset: An offset for the final output hashing seed to decorrelate values.
 * int finalRandSwitch: A flag to toggle between raw quantized waveform (0) or hashed random output (1).
 * const FPSR_Wavetable* custom_wt: Optional custom wavetable descriptor (NULL falls back to canonical sine).
 * 
 * @return 
 * when finalRandSwitch is 0: The raw quantized waveform value [0.0, 1.0].
 * when finalRandSwitch is 1: A pseudo-random float value between 0.0 and 1.0 that holds for the quantized duration.
 */
double fpsr_qs_base(
    int64_t frame,
    int streamsNumber,
    int inter_op,
    int wave_mode,
    int64_t macroPeriod,
    int64_t macroPeriodOffset,
    double baseWaveFreq,
    double freqMultMin,
    double freqMultMax,
    int64_t streamsBaseOffset,
    int64_t phaseOffsetJitter,
    int64_t quantDurMin,
    int64_t quantDurMax,
    int quantLevelMin,
    int quantLevelMax,
    int64_t freqSeed,
    int64_t phaseSeed,
    int64_t durSeed,
    int64_t waveSeed,
    int64_t valueSeedOffset,
    int finalRandSwitch,
    const FPSR_Wavetable* custom_wt)
{
    // =========================================================================
    // Comprehensive Guard Clauses and Input Sanitization
    // =========================================================================

    // 1. Check custom wavetable validity
    int has_custom_wt = (custom_wt != NULL && custom_wt->data != NULL && custom_wt->size > 0);

    // 2. Stream & period counts: prevent division-by-zero or zero/negative loops
    if (streamsNumber < 1) { streamsNumber = 1; }
    if (macroPeriod < 1)   { macroPeriod = 1; }

    // 3. Inter-stream operation & wave mode normalization
    if (inter_op < FPSR_INTER_SWITCH || inter_op > FPSR_INTER_MAX) {
        inter_op = FPSR_INTER_SWITCH;
    }
    if (wave_mode < FPSR_WAVE_ALL_SINE || wave_mode > FPSR_WAVE_STOCHASTIC_MORPH) {
        wave_mode = FPSR_WAVE_ALL_SINE;
    }

    // 4. Frequency Multipliers: swap inverted range so spread is preserved, clamp negatives
    if (freqMultMax < freqMultMin) {
        double temp_freq = freqMultMin;
        freqMultMin = freqMultMax;
        freqMultMax = temp_freq;
    }
    if (freqMultMin < 0.0) { freqMultMin = 0.0; }
    if (freqMultMax < 0.0) { freqMultMax = 0.0; }

    // 5. Quantisation Duration: swap inverted range, enforce minimum duration of 1 frame
    if (quantDurMax < quantDurMin) {
        int64_t temp_dur = quantDurMin;
        quantDurMin = quantDurMax;
        quantDurMax = temp_dur;
    }
    if (quantDurMin < 1) { quantDurMin = 1; }
    if (quantDurMax < 1) { quantDurMax = 1; }

    // 6. Quantisation Levels: swap inverted range, enforce minimum discrete step of 1
    if (quantLevelMax < quantLevelMin) {
        int temp_lvl = quantLevelMin;
        quantLevelMin = quantLevelMax;
        quantLevelMax = temp_lvl;
    }
    if (quantLevelMin < 1) { quantLevelMin = 1; }
    if (quantLevelMax < 1) { quantLevelMax = 1; }

    // 7. Phase Jitter: treat negative radius as absolute; guard against INT64_MAX overflow
    if (phaseOffsetJitter < 0) { 
        phaseOffsetJitter = (phaseOffsetJitter == INT64_MIN) ? INT64_MAX : -phaseOffsetJitter; 
    }
    if (phaseOffsetJitter > (INT64_MAX - 1) / 2) {
        phaseOffsetJitter = (INT64_MAX - 1) / 2;
    }

    // 8. Safe range derivations with integer overflow protection
    int64_t dur_range = quantDurMax - quantDurMin + 1;
    if (dur_range < 1) { dur_range = 1; }

    int64_t level_range = (int64_t)quantLevelMax - (int64_t)quantLevelMin + 1;
    if (level_range < 1) { level_range = 1; }


    // =========================================================================
    // BRANCH A: Fast-Path Time-Division Switching Mode (inter_op == 0)
    // =========================================================================
    // Only the single active stream 'k' is evaluated. Pure O(1) stateless compute.
    if (inter_op == FPSR_INTER_SWITCH) {
        int64_t switched_frame = frame + macroPeriodOffset;
        int64_t macro_cycle_idx;
        if (switched_frame >= 0) {
            macro_cycle_idx = switched_frame / macroPeriod;
        } else {
            macro_cycle_idx = (switched_frame - (macroPeriod - 1)) / macroPeriod;
        }
        int64_t k = i64_floor_mod(macro_cycle_idx, (int64_t)streamsNumber);
        uint64_t k_salt = splitmix64((uint64_t)k);

        // Procedural stream properties
        double freq_rand = portable_rand_u64((uint64_t)freqSeed ^ k_salt);
        double active_freq_mult = freqMultMin + freq_rand * (freqMultMax - freqMultMin);

        double phase_rand = portable_rand_u64((uint64_t)phaseSeed ^ k_salt);
        int64_t jitter_range = (2 * phaseOffsetJitter) + 1;
        int64_t active_phase_jitter = (int64_t)floor(phase_rand * (double)jitter_range) - phaseOffsetJitter;
        int64_t active_phase_offset = (k * streamsBaseOffset) + active_phase_jitter;
        
        double dur_rand = portable_rand_u64((uint64_t)durSeed ^ k_salt);
        int64_t active_quant_dur = quantDurMin + (int64_t)floor(dur_rand * (double)dur_range);
        if (active_quant_dur < 1) { active_quant_dur = 1; }

        // Plateau anchor and quantisation levels
        int64_t quant_plateau_anchor = i64_align_down(frame + active_phase_offset, active_quant_dur);
        uint64_t quant_seed = (uint64_t)quant_plateau_anchor ^ (k_salt * 0x9E3779B97F4A7C15ULL);
        double rand_for_quant_level = portable_rand_u64(quant_seed);

        int64_t active_quant_level = (int64_t)quantLevelMin + (int64_t)floor(rand_for_quant_level * (double)level_range);
        if (active_quant_level < 1) { active_quant_level = 1; }

        // Carrier phase and wavetable blend sampling
        double phase = ((double)active_phase_offset + (double)frame) * baseWaveFreq * active_freq_mult;
        double w = fpsr_calc_wave_weight((int)k, streamsNumber, wave_mode, k_salt, waveSeed, has_custom_wt);

        double raw_sample;
        if (w <= 0.0) {
            raw_sample = fpsr_sample_wavetable(phase, &FPSR_DEFAULT_SINE_WAVETABLE);
        } else if (w >= 1.0) {
            raw_sample = fpsr_sample_wavetable(phase, custom_wt);
        } else {
            double s_sine = fpsr_sample_wavetable(phase, &FPSR_DEFAULT_SINE_WAVETABLE);
            double s_cust = fpsr_sample_wavetable(phase, custom_wt);
            raw_sample = (1.0 - w) * s_sine + w * s_cust;
        }

        double quant_denom = (double)active_quant_level;
        double active_val = floor(raw_sample * quant_denom) / quant_denom;

        // Stage 4: Output Decorrelation / Spatial Hashing
        if (finalRandSwitch == 1) {
            int64_t hashed_int = (int64_t)floor(active_val * 1000000.0);
            uint64_t final_seed = (uint64_t)hashed_int + (uint64_t)valueSeedOffset + (uint64_t)quant_plateau_anchor;
            return portable_rand_u64(final_seed);
        }
        return active_val;
    }

    // =========================================================================
    // BRANCH B: Compositing Modes (inter_op > 0)
    // =========================================================================
    // Evaluates all N parallel streams on-the-fly and folds them together.
    // Zero memory allocated: all accumulators and seeds stay in CPU registers.
    double composite_val = 0.0;
    double ring_mod_acc  = 1.0;
    uint64_t composite_plateau_hash = 0ULL;

    for (int k = 0; k < streamsNumber; ++k) {
        uint64_t k_salt = splitmix64((uint64_t)k);

        // Procedural synthesis of stream k
        double freq_rand = portable_rand_u64((uint64_t)freqSeed ^ k_salt);
        double active_freq_mult = freqMultMin + freq_rand * (freqMultMax - freqMultMin);

        double phase_rand = portable_rand_u64((uint64_t)phaseSeed ^ k_salt);
        int64_t jitter_range = (2 * phaseOffsetJitter) + 1;
        int64_t active_phase_jitter = (int64_t)floor(phase_rand * (double)jitter_range) - phaseOffsetJitter;
        int64_t active_phase_offset = (k * streamsBaseOffset) + active_phase_jitter;

        double dur_rand = portable_rand_u64((uint64_t)durSeed ^ k_salt);
        int64_t active_quant_dur = quantDurMin + (int64_t)floor(dur_rand * (double)dur_range);
        if (active_quant_dur < 1) { active_quant_dur = 1; }

        int64_t quant_plateau_anchor = i64_align_down(frame + active_phase_offset, active_quant_dur);
        uint64_t quant_seed = (uint64_t)quant_plateau_anchor ^ (k_salt * 0x9E3779B97F4A7C15ULL);
        double rand_for_quant_level = portable_rand_u64(quant_seed);

        int64_t active_quant_level = (int64_t)quantLevelMin + (int64_t)floor(rand_for_quant_level * (double)level_range);
        if (active_quant_level < 1) { active_quant_level = 1; }

        // Carrier phase and wavetable blend sampling
        double phase = ((double)active_phase_offset + (double)frame) * baseWaveFreq * active_freq_mult;
        double w = fpsr_calc_wave_weight(k, streamsNumber, wave_mode, k_salt, waveSeed, has_custom_wt);

        double raw_sample;
        if (w <= 0.0) {
            raw_sample = fpsr_sample_wavetable(phase, &FPSR_DEFAULT_SINE_WAVETABLE);
        } else if (w >= 1.0) {
            raw_sample = fpsr_sample_wavetable(phase, custom_wt);
        } else {
            double s_sine = fpsr_sample_wavetable(phase, &FPSR_DEFAULT_SINE_WAVETABLE);
            double s_cust = fpsr_sample_wavetable(phase, custom_wt);
            raw_sample = (1.0 - w) * s_sine + w * s_cust;
        }

        double quant_denom = (double)active_quant_level;
        double stream_val = floor(raw_sample * quant_denom) / quant_denom;

        // Mix this stream's plateau anchor into the composite hash
        composite_plateau_hash ^= splitmix64((uint64_t)quant_plateau_anchor + k_salt);

        // Inter-stream fold
        if (k == 0) {
            composite_val = stream_val;
            ring_mod_acc  = (2.0 * stream_val) - 1.0; // Map unipolar [0, 1] to bipolar [-1, +1]
        } else {
            switch (inter_op) {
                case FPSR_INTER_ADD_WRAP:
                    composite_val += stream_val;
                    break;
                case FPSR_INTER_AVERAGE:
                    composite_val += stream_val;
                    break;
                case FPSR_INTER_RING_MOD:
                    // 4-Quadrant Ring Modulation: Multiply centered [-1, 1] bipolar factors
                    ring_mod_acc *= ((2.0 * stream_val) - 1.0);
                    break;
                case FPSR_INTER_MIN:
                    if (stream_val < composite_val) { composite_val = stream_val; }
                    break;
                case FPSR_INTER_MAX:
                    if (stream_val > composite_val) { composite_val = stream_val; }
                    break;
                default:
                    composite_val += stream_val;
                    break;
            }
        }
    }

    // Post-normalization for compositing modes
    if (inter_op == FPSR_INTER_ADD_WRAP) {
        // Wavefolder wrap-around into [0.0, 1.0)
        composite_val = composite_val - floor(composite_val);
    } else if (inter_op == FPSR_INTER_AVERAGE) {
        // Arithmetic mean
        composite_val = composite_val / (double)streamsNumber;
    } else if (inter_op == FPSR_INTER_RING_MOD) {
        // Map back from bipolar [-1.0, +1.0] to unipolar [0.0, 1.0]
        composite_val = 0.5 * (ring_mod_acc + 1.0);
        if (composite_val < 0.0) composite_val = 0.0;
        if (composite_val > 1.0) composite_val = 1.0;
    }

    // Stage 4: Output Decorrelation / Spatial Hashing
    if (finalRandSwitch == 1) {
        int64_t hashed_int = (int64_t)floor(composite_val * 1000000.0);
        uint64_t final_seed = (uint64_t)hashed_int + (uint64_t)valueSeedOffset + composite_plateau_hash;
        return portable_rand_u64(final_seed);
    }

    return composite_val;
}


/******************************************************************************/
/* FPS-R: Bitwise Decode (BD)                                                 */
/******************************************************************************/

// Bit-width used for chunked bit operations.
// It must remain 64 for deterministic compatibility with SplitMix64 and the 64-bit masking below. DO NOT MODIFY.
#define CHUNK_BITS 64
// Safety limit for stack allocation in fpsr_bd_base to prevent stack overflow.
#define BD_MAX_STACK_BLOCK_SIZE 8192

// ============================================================================
// Bitwise Decode (BD) Operation Modes
// ============================================================================
typedef enum {
    FPSR_BD_INTRA_NONE           = 0, // Bypass: raw bitstream unmodified
    FPSR_BD_INTRA_NOT            = 1, // Invert: bitwise NOT (~x)
    FPSR_BD_INTRA_LSHIFT         = 2, // Static logical left shift (x << staticShiftAmount)
    FPSR_BD_INTRA_RSHIFT         = 3, // Static logical right shift (x >> staticShiftAmount)
    FPSR_BD_INTRA_ROTL           = 4, // Static circular left rotation
    FPSR_BD_INTRA_ROTR           = 5, // Static circular right rotation
    FPSR_BD_INTRA_LSHIFT_DYNAMIC = 6, // Dynamic paired left shift (controller-driven)
    FPSR_BD_INTRA_RSHIFT_DYNAMIC = 7, // Dynamic paired right shift (controller-driven)
    FPSR_BD_INTRA_ROTL_DYNAMIC   = 8, // Dynamic paired circular left rotation
    FPSR_BD_INTRA_ROTR_DYNAMIC   = 9  // Dynamic paired circular right rotation
} FPSR_BdIntraOp;

typedef enum {
    FPSR_BD_INTER_SWITCH = 0, // Time-Division Multiplexing: single active stream via macroPeriod (O(1))
    FPSR_BD_INTER_XOR    = 1, // Bitwise XOR (^): parity across streams
    FPSR_BD_INTER_OR     = 2, // Bitwise OR  (|): union across streams
    FPSR_BD_INTER_AND    = 3  // Bitwise AND (&): intersection across streams
} FPSR_BdInterOp;

// --- Bitwise Rotation Helpers ---
// Performs a circular (rotate) left shift on a 64-bit unsigned integer.
static inline uint64_t u64_circular_left_shift(uint64_t value, int shift) {
    // The modulo operator ensures the shift amount is always within [0, CHUNK_BITS-1],
    // preventing undefined behavior from shifts >= the type's bit-width.
    int s = shift % CHUNK_BITS;
    if (s == 0) return value;
    // The C standard guarantees that for unsigned types, right-shift is a logical shift
    // (fills with zeros), which is the correct behavior for rotation.
    return (value << s) | (value >> (CHUNK_BITS - s));
}

// Performs a circular (rotate) right shift on a 64-bit unsigned integer.
static inline uint64_t u64_circular_right_shift(uint64_t value, int shift) {
    // The modulo operator ensures the shift amount is always within [0, CHUNK_BITS-1],
    // preventing undefined behavior.
    int s = shift % CHUNK_BITS;
    if (s == 0) return value;
    // The right-shift on the unsigned 'value' is a well-defined logical shift.
    return (value >> s) | (value << (CHUNK_BITS - s));
}

// Helper to get a specific bit from a chunk array, matching Python's out-of-bounds logic
static inline int get_bit(int64_t n, int64_t block_size, const uint64_t* chunks, int64_t num_chunks) {
    if (n < 0 || n >= block_size) return 0;
    // Bit ordering: chunk_index progresses block-wise, bit_index is LSB-first within a chunk.
    int64_t chunk_index = n / CHUNK_BITS;
    int bit_index = n % CHUNK_BITS;
    if (chunk_index >= num_chunks) return 0;
    return (int)((chunks[chunk_index] >> bit_index) & 1ULL);
}

/**
 * @brief Generates a phrased random value by decoding a deterministically generated bitstream.
 * @details This algorithm is stateless. For any given frame, it calculates its state by:
 * 1. Finding the start of its macro-block (`outer_anchor`).
 * 2. Evaluating either a single routed active stream (FPSR_BD_INTER_SWITCH) or all N parallel streams.
 * 3. Applying unary/paired transformations (`intraOp`).
 * 4. Combining streams with bitwise operations (`interOp`).
 * 5. Scanning backwards for the last bit-flip to generate a phrase-locked seed.
 * 
 * int64_t frame: The current frame or time input coordinate.
 * int64_t blockSize: The size of the macro-rhythm in frames (must be > 0).
 * int streamsNumber: The number of parallel bitstreams to generate (clamped to >= 1).
 * int64_t streamsOffset: Frame seed offset added per stream index (k * streamsOffset).
 * int intraOp: Intra-stream operation mode (see FPSR_BdIntraOp):
 *      --- Static Operations (single stream, fixed shift) ---
 *      0: FPSR_BD_INTRA_NONE           - Bypass: raw bitstream unmodified.
 *      1: FPSR_BD_INTRA_NOT            - Invert: bitwise NOT (~x) flips every bit.
 *      2: FPSR_BD_INTRA_LSHIFT         - Static Left Shift: x << staticShiftAmount (zeros shifted in at LSB).
 *      3: FPSR_BD_INTRA_RSHIFT         - Static Right Shift: x >> staticShiftAmount (zeros shifted in at MSB).
 *      4: FPSR_BD_INTRA_ROTL           - Static Circular Left Rotation: bits shifted off MSB wrap around to LSB.
 *      5: FPSR_BD_INTRA_ROTR           - Static Circular Right Rotation: bits shifted off LSB wrap around to MSB.
 *      --- Dynamic Operations (stream pairs: even = payload data, odd = shift controller) ---
 *      6: FPSR_BD_INTRA_LSHIFT_DYNAMIC - Dynamic Left Shift: payload shifted left by controller chunk bits.
 *      7: FPSR_BD_INTRA_RSHIFT_DYNAMIC - Dynamic Right Shift: payload shifted right by controller chunk bits.
 *      8: FPSR_BD_INTRA_ROTL_DYNAMIC   - Dynamic Circular Left Rotation: payload rotated left by controller chunk bits.
 *      9: FPSR_BD_INTRA_ROTR_DYNAMIC   - Dynamic Circular Right Rotation: payload rotated right by controller chunk bits.
 * int dynamicShiftBits: For dynamic ops (6-9), the bit-depth of the controller window (clamped to [1, 6]).
 *      Specifies how many lower bits of each controller chunk are read to determine shift amount:
 *      e.g., 3 bits = shift range [0, 7]; 6 bits = full 64-bit chunk shift range [0, 63].
 * int staticShiftAmount: For static shift/rotate ops (2-5), the fixed bit count to shift (masked to [0, 63]).
 * int interOp: Inter-stream combination operation (see FPSR_BdInterOp):
 *      0: FPSR_BD_INTER_SWITCH - Time-Division Multiplexing: evaluates ONLY the active stream chosen by macroPeriod (O(1) compute).
 *      1: FPSR_BD_INTER_XOR    - Modulo-2 parity sum across all streams (^). Default multi-stream mode.
 *      2: FPSR_BD_INTER_OR     - Bitwise envelope union (|): high bit density / dense pulse clusters.
 *      3: FPSR_BD_INTER_AND    - Bitwise envelope intersection (&): low bit density / sparse syncopated pulses.
 * int64_t macroPeriod: Switch interval in frames (active only when interOp == FPSR_BD_INTER_SWITCH / 0).
 * int64_t macroPeriodOffset: Clock phase offset for the switch clock (active only when interOp == FPSR_BD_INTER_SWITCH / 0).
 * int64_t valueSeedOffset: Spatial hash offset added to the final output seed to decorrelate values.
 * @return A deterministic, phrased pseudo-random double between 0.0 and 1.0.
 */
double fpsr_bd_base(
    int64_t frame,
    int64_t blockSize,
    int streamsNumber,
    int64_t streamsOffset,
    int intraOp,
    int dynamicShiftBits,
    int staticShiftAmount,
    int interOp,
    int64_t macroPeriod,
    int64_t macroPeriodOffset,
    int64_t valueSeedOffset
) {
    if (blockSize <= 0) blockSize = 1;
    if (streamsNumber < 1) streamsNumber = 1;
    if (macroPeriod < 1) macroPeriod = 1;
    if (intraOp < FPSR_BD_INTRA_NONE || intraOp > FPSR_BD_INTRA_ROTR_DYNAMIC) {
        intraOp = FPSR_BD_INTRA_NONE;
    }
    if (interOp < FPSR_BD_INTER_SWITCH || interOp > FPSR_BD_INTER_AND) {
        interOp = FPSR_BD_INTER_XOR;
    }
    
    // --- Hardening: Sanitize static_shift_amount to prevent Undefined Behavior ---
    // This ensures the shift is always within the valid range [0, 63].
    int sanitized_static_shift = staticShiftAmount & (CHUNK_BITS - 1);
    int is_dynamic = (intraOp >= FPSR_BD_INTRA_LSHIFT_DYNAMIC && intraOp <= FPSR_BD_INTRA_ROTR_DYNAMIC);

    // max_bits_for_shift is ceil(log2(CHUNK_BITS)), which is 6 for 64-bit chunks.
    int max_bits_for_shift = 6;
    int bit_mask_size = dynamicShiftBits;
    if (bit_mask_size < 1) bit_mask_size = 1;
    if (bit_mask_size > max_bits_for_shift) bit_mask_size = max_bits_for_shift;
    uint64_t bit_mask = (1ULL << bit_mask_size) - 1ULL;

    // --- Step 1: Find the Outer Anchor for the macro-block ---
    int64_t outer_anchor = i64_align_down(frame, blockSize);
    int64_t num_chunks = (blockSize + (CHUNK_BITS - 1)) / CHUNK_BITS;
    // safer memory allocation with overflow checks
    size_t chunk_data_sz = (size_t)num_chunks * sizeof(uint64_t);

    // =========================================================================
    // BRANCH A: Fast-Path Single-Stream Phrasing (interOp == FPSR_BD_INTER_SWITCH)
    // =========================================================================
    // Only the single active stream 'k' (and its paired controller if dynamic) is evaluated.
    if (interOp == FPSR_BD_INTER_SWITCH) {
        int64_t switched_frame = frame + macroPeriodOffset;
        int64_t macro_cycle_idx;
        if (switched_frame >= 0) {
            macro_cycle_idx = switched_frame / macroPeriod;
        } else {
            macro_cycle_idx = (switched_frame - (macroPeriod - 1)) / macroPeriod;
        }
        int64_t active_k = i64_floor_mod(macro_cycle_idx, (int64_t)streamsNumber);

        // Needs at most 2 streams: active data stream and paired controller stream (if dynamic)
        uint64_t* final_chunks = (uint64_t*)malloc(chunk_data_sz * (is_dynamic ? 2 : 1));
        if (!final_chunks) return 0.0;

        uint64_t* data_stream = final_chunks;
        int64_t stream_seed = outer_anchor + (active_k * streamsOffset);
        for (int64_t j = 0; j < num_chunks; ++j) {
            data_stream[j] = splitmix64((uint64_t)(stream_seed + j));
        }

        // Apply intra-stream transformation
        if (is_dynamic && streamsNumber > 1) {
            uint64_t* controller_stream = final_chunks + num_chunks;
            int64_t ctrl_k = (active_k + 1) % streamsNumber;
            int64_t ctrl_seed = outer_anchor + (ctrl_k * streamsOffset);
            for (int64_t j = 0; j < num_chunks; ++j) {
                uint64_t ctrl_val = splitmix64((uint64_t)(ctrl_seed + j));
                int dynamic_shift = (int)(ctrl_val & bit_mask);
                switch (intraOp) {
                    case FPSR_BD_INTRA_LSHIFT_DYNAMIC: data_stream[j] = data_stream[j] << (dynamic_shift % CHUNK_BITS); break;
                    case FPSR_BD_INTRA_RSHIFT_DYNAMIC: data_stream[j] = data_stream[j] >> (dynamic_shift % CHUNK_BITS); break;
                    case FPSR_BD_INTRA_ROTL_DYNAMIC:   data_stream[j] = u64_circular_left_shift(data_stream[j], dynamic_shift); break;
                    case FPSR_BD_INTRA_ROTR_DYNAMIC:   data_stream[j] = u64_circular_right_shift(data_stream[j], dynamic_shift); break;
                    default: break;
                }
            }
        } else if (!is_dynamic) {
            for (int64_t j = 0; j < num_chunks; ++j) {
                switch (intraOp) {
                    case FPSR_BD_INTRA_NOT:    data_stream[j] = ~data_stream[j]; break;
                    case FPSR_BD_INTRA_LSHIFT: data_stream[j] = data_stream[j] << sanitized_static_shift; break;
                    case FPSR_BD_INTRA_RSHIFT: data_stream[j] = data_stream[j] >> sanitized_static_shift; break;
                    case FPSR_BD_INTRA_ROTL:   data_stream[j] = u64_circular_left_shift(data_stream[j], sanitized_static_shift); break;
                    case FPSR_BD_INTRA_ROTR:   data_stream[j] = u64_circular_right_shift(data_stream[j], sanitized_static_shift); break;
                    default: break;
                }
            }
        }

        // Decode bitstream: find last bit flip position
        int64_t current_pos_in_block = frame - outer_anchor;
        int64_t last_flip_pos = 0;
        for (int64_t i = current_pos_in_block; i > 0; --i) {
            if (get_bit(i, blockSize, data_stream, num_chunks) != get_bit(i - 1, blockSize, data_stream, num_chunks)) {
                last_flip_pos = i;
                break;
            }
        }

        uint64_t final_seed = (uint64_t)outer_anchor + (uint64_t)last_flip_pos + (uint64_t)valueSeedOffset + (uint64_t)active_k;
        double result = portable_rand_u64(final_seed);
        free(final_chunks);
        return result;
    }

    // =========================================================================
    // BRANCH B: Full Multi-Stream Compositing Modes (XOR, OR, AND)
    // =========================================================================
    // --- Safer Memory Allocation with comprehensive overflow checks ---
    if (streamsNumber > 0 && (SIZE_MAX / (size_t)streamsNumber < chunk_data_sz)) {
        fprintf(stderr, "ERROR in fpsr_bd_base: Overflow calculating total_chunk_data_sz. Returning 0.0.\n");
        return 0.0;
    }
    size_t total_chunk_data_sz = (size_t)streamsNumber * chunk_data_sz;

    if ((SIZE_MAX / sizeof(uint64_t*)) / 2 < (size_t)streamsNumber) {
        fprintf(stderr, "ERROR in fpsr_bd_base: Overflow calculating ptr_arrays_sz. Returning 0.0.\n");
        return 0.0;
    }
    size_t ptr_arrays_sz = (size_t)streamsNumber * sizeof(uint64_t*) * 2; // raw_streams pointers + transformed_streams pointers

    if (SIZE_MAX - ptr_arrays_sz < chunk_data_sz) {
        fprintf(stderr, "ERROR in fpsr_bd_base: Overflow calculating total_alloc_size (step 1). Returning 0.0.\n");
        return 0.0;
    }
    size_t temp_size = ptr_arrays_sz + chunk_data_sz; // Size for pointers + final_chunks
    if (SIZE_MAX - temp_size < 2 * total_chunk_data_sz) {
        fprintf(stderr, "ERROR in fpsr_bd_base: Overflow calculating total_alloc_size (step 2). Returning 0.0.\n");
        return 0.0;
    }
    size_t total_alloc_size = temp_size + (2 * total_chunk_data_sz); // final calculation

    void* buffer_base = malloc(total_alloc_size);
    if (!buffer_base) {
        fprintf(stderr, "ERROR in fpsr_bd_base: malloc failed to allocate %zu bytes. Returning 0.0.\n", total_alloc_size);
        return 0.0;
    }

    // Carve up the single buffer into the pointer arrays and per-stream chunk arrays.
    uint8_t* p = (uint8_t*)buffer_base;
    uint64_t** raw_streams = (uint64_t**)p;
    p += streamsNumber * sizeof(uint64_t*);
    uint64_t** transformed_streams = (uint64_t**)p;
    p += streamsNumber * sizeof(uint64_t*);

    for (int i = 0; i < streamsNumber; ++i) {
        raw_streams[i] = (uint64_t*)p;
        p += chunk_data_sz;
    }
    for (int i = 0; i < streamsNumber; ++i) {
        transformed_streams[i] = (uint64_t*)p;
        p += chunk_data_sz;
    }
    uint64_t* final_chunks = (uint64_t*)p;

    // --- Safety: Initialize transformed_streams to zero ---
    for (int i = 0; i < streamsNumber; ++i) {
        memset(transformed_streams[i], 0, chunk_data_sz);
    }

    // --- Step 2: Generate the raw bitstream(s) for the entire block ---
    for (int i = 0; i < streamsNumber; ++i) {
        // Casting negative offsets to uint64_t is well-defined and deterministic.
        int64_t stream_seed = outer_anchor + (i * streamsOffset);
        for (int64_t j = 0; j < num_chunks; ++j) {
            raw_streams[i][j] = splitmix64((uint64_t)(stream_seed + j));
        }
    }

    // --- Step 3: Apply Intra-Stream Transformations ---
    int num_transformed_streams = is_dynamic ? (streamsNumber / 2 + streamsNumber % 2) : streamsNumber;

    if (is_dynamic) {
        // For dynamic ops, streams are processed in pairs (data, controller).
        for (int i = 0; i < streamsNumber / 2; ++i) {
            int data_idx = i * 2;
            int controller_idx = i * 2 + 1;
            int target_idx = i;

            uint64_t* data_stream = raw_streams[data_idx];
            uint64_t* controller_stream = raw_streams[controller_idx];

            for (int64_t j = 0; j < num_chunks; ++j) {
                int dynamic_shift = (int)(controller_stream[j] & bit_mask); // Shift amount is derived from controller
                switch (intraOp) {
                    case FPSR_BD_INTRA_LSHIFT_DYNAMIC: transformed_streams[target_idx][j] = data_stream[j] << (dynamic_shift % CHUNK_BITS); break;
                    case FPSR_BD_INTRA_RSHIFT_DYNAMIC: transformed_streams[target_idx][j] = data_stream[j] >> (dynamic_shift % CHUNK_BITS); break;
                    case FPSR_BD_INTRA_ROTL_DYNAMIC:   transformed_streams[target_idx][j] = u64_circular_left_shift(data_stream[j], dynamic_shift); break;
                    case FPSR_BD_INTRA_ROTR_DYNAMIC:   transformed_streams[target_idx][j] = u64_circular_right_shift(data_stream[j], dynamic_shift); break;
                    default: transformed_streams[target_idx][j] = data_stream[j]; break;
                }
            }
        }
        // If there's an odd number of streams, the last one is unpaired and copied directly.
        if (streamsNumber % 2 != 0) {
            int last_raw_idx = streamsNumber - 1;
            int last_target_idx = num_transformed_streams - 1;
            memcpy(transformed_streams[last_target_idx], raw_streams[last_raw_idx], chunk_data_sz);
        }
    } else { // Static operations
        for (int i = 0; i < streamsNumber; ++i) {
            for (int64_t j = 0; j < num_chunks; ++j) {
                switch (intraOp) {
                    case FPSR_BD_INTRA_NOT:    transformed_streams[i][j] = ~raw_streams[i][j]; break;
                    case FPSR_BD_INTRA_LSHIFT: transformed_streams[i][j] = raw_streams[i][j] << sanitized_static_shift; break;
                    case FPSR_BD_INTRA_RSHIFT: transformed_streams[i][j] = raw_streams[i][j] >> sanitized_static_shift; break;
                    case FPSR_BD_INTRA_ROTL:   transformed_streams[i][j] = u64_circular_left_shift(raw_streams[i][j], sanitized_static_shift); break;
                    case FPSR_BD_INTRA_ROTR:   transformed_streams[i][j] = u64_circular_right_shift(raw_streams[i][j], sanitized_static_shift); break;
                    default:                   transformed_streams[i][j] = raw_streams[i][j]; break; // "none"
                }
            }
        }
    }

    // --- Step 4: Combine Streams with Inter-Stream Operation ---
    if (num_transformed_streams > 0) {
        memcpy(final_chunks, transformed_streams[0], chunk_data_sz);
        for (int i = 1; i < num_transformed_streams; ++i) {
            for (int64_t j = 0; j < num_chunks; ++j) {
                if (interOp == FPSR_BD_INTER_OR) {
                    final_chunks[j] |= transformed_streams[i][j];
                } else if (interOp == FPSR_BD_INTER_AND) {
                    final_chunks[j] &= transformed_streams[i][j];
                } else {
                    final_chunks[j] ^= transformed_streams[i][j]; // "xor" is default
                }
            }
        }
    } else {
        memset(final_chunks, 0, chunk_data_sz);
    }

    // --- Step 5: Decode the final bitstream ---
    int64_t current_pos_in_block = frame - outer_anchor;
    int64_t last_flip_pos = 0;
    // Scan backwards from the current frame's position to find the most recent bit flip.
    // If no flip is found (constant bitstream), last_flip_pos remains 0.
    // The hold is defined by the distance to this last flip.
    for (int64_t i = current_pos_in_block; i > 0; --i) {
        if (get_bit(i, blockSize, final_chunks, num_chunks) != get_bit(i - 1, blockSize, final_chunks, num_chunks)) {
            last_flip_pos = i;
            break;
        }
    }

    // --- Step 6: Generate the final random value from the last bit-flip position ---
    // The seed is a combination of the block start, the position of the last flip,
    // and a user-provided offset, ensuring a unique value for each held segment.
    uint64_t final_seed = (uint64_t)outer_anchor + (uint64_t)last_flip_pos + (uint64_t)valueSeedOffset;
    double result = portable_rand_u64(final_seed);

    // --- Cleanup for heap allocation ---
    free(buffer_base);

    return result;
}

//-----------------------------------------------------------------------------/
// FPS-R: Hash (H)                                                             /
//-----------------------------------------------------------------------------/
/**
 * @brief Pure coordinate-hash baseline (Stateless Continuous Noise).
 * @details
 * This base helper treats the provided 64-bit coordinate (typically the frame/time)
 * as the deterministic seed for the canonical portable spatial hash (SplitMix64 -> double).
 * It intentionally bypasses all non-linear phrasing wrappers (SM, TM) to provide 
 * continuous stochastic entropy.
 * Callers are responsible for composing any richer coordinate or seed (e.g. frame + offset,
 * spatial encoding, or packing multiple integers) into the single int64_t argument.
 * This keeps the function's responsibility narrow and consistent with the other
 * fpsr_*_base functions that accept only a single frame/coordinate argument.
 *
 * @param frame  A 64-bit coordinate (e.g. frame/time or caller-encoded coordinate+seed).
 * @return       A deterministic pseudo-random double in [0.0, 1.0).
 */
double fpsr_h_base(int64_t frame)
{
    uint64_t seed = (uint64_t)frame;
    return portable_rand_u64(seed);
}
 
 

/******************************************************************************/
/* Main function to demonstrate usage of FPS-R algorithms                     */
/******************************************************************************/
int main() {

    // algorithms: 0 - sm, 1 - tm, 2 - qs, 3 - bd
    int algo = 3; // Change this value to 0, 1, 2, or 3 to test different algorithms
    char algo_name[][3] = {"SM", "TM", "QS", "BD"}; // Names for the algorithms
    printf("Using algorithm FPS-R: %s\n", algo_name[algo]);

    int start_frames[] = {90, 100, 103, 100}; // starting frames for each algorithm
    int num_frames = 30; // run a loop of x frames to demonstrate changes
    
    // create main for loop to demonstrate changes
    for (int loop_frame = 0; loop_frame < num_frames; loop_frame++) {
        // printf("Frame %d\n", i);
    
        int frame = loop_frame + start_frames[algo]; // starting frame for the selected algorithm
        float randVal = 0.0; // variable to hold the random value output
        float randVal_previous = 0.0; // variable to hold the previous frame's random value
        int changed = 0; // Variable to track if the value has changed

        if (algo == 0) {
            // --------------------------------------------------------------------------
            // Sample code to call the FPS-R:SM function
            // --------------------------------------------------------------------------
            // Parameters
            // int frame = 90;       // Replace with the current frame value
            int holdMin = 7;         // probable minimum held period
            int holdMax = 9;         // maximum held period before cycling
            int period = 6;          // sampling cycle timing
            int periodOffset = -41;  // offsets the duration sampling phase
            int holdOffset = 23;     // offsets the plateau coordinate phase
            int valueSeedOffset = 0; // seed offset for final value hashing
            int finalRandSwitch = 1; // 1 to apply the final randomisation step, 0 to skip it
            
            // Call the FPS-R:SM function
            // call to fpsr_sm for the current frame
            randVal = 
                (float)fpsr_sm_base(
                    (int64_t)frame, (int64_t)holdMin, (int64_t)holdMax, 
                    (int64_t)period, (int64_t)periodOffset, (int64_t)holdOffset,
                    valueSeedOffset, finalRandSwitch);
            // another call to fpsr_sm for the previous frame
            randVal_previous = 
                (float)fpsr_sm_base(
                    (int64_t)(frame - 1), (int64_t)holdMin, (int64_t)holdMax, 
                    (int64_t)period, (int64_t)periodOffset, (int64_t)holdOffset,
                    valueSeedOffset, finalRandSwitch);
            changed = 0;
            if (randVal != randVal_previous) {
                changed = 1; // value has changed from the previous frame
            }
        }
        
        else if (algo == 1) {
            // --------------------------------------------------------------------------
            // Sample code to call the FPS-R:TM function (Toggled Modulo)
            // --------------------------------------------------------------------------
            // Parameters
            // int frame = 100;              // Replace with the current frame value
            int64_t periodA = 8;             // The first hold duration (in frames)
            int64_t periodB = 5;             // The second hold duration (in frames)
            int64_t macroPeriod = 6;         // The toggle interval to switch between periodA and periodB
            int64_t macroPeriodOffset = 15;  // Phase offset for the toggle clock
            int64_t periodAOffset = 0;       // Phase offset for the hold plateau during period A
            int64_t periodBOffset = 23;      // Phase offset for the hold plateau during period B
            int64_t valueSeedOffset = 0;     // Spatial hash seed offset for final value hashing
            int finalRandSwitch = 1;         // 1 to apply the final randomisation step, 0 to skip it
            
            // Call the FPS-R:TM function
            // call to fpsr_tm_base for the current frame
            randVal = 
                (float)fpsr_tm_base(
                    (int64_t)frame, periodA, periodB, 
                    macroPeriod, macroPeriodOffset,
                    periodAOffset, periodBOffset,
                    valueSeedOffset, finalRandSwitch);
            // another call to fpsr_tm_base for the previous frame
            randVal_previous = 
                (float)fpsr_tm_base(
                    (int64_t)(frame - 1), periodA, periodB, 
                    macroPeriod, macroPeriodOffset,
                    periodAOffset, periodBOffset,
                    valueSeedOffset, finalRandSwitch);
            changed = 0;
            if (randVal != randVal_previous) {
                changed = 1; // value has changed from the previous frame
            }
        }
        
        else if (algo == 2) {
            // --------------------------------------------------------------------------
            // Sample code to call the FPS-R:QS function (Multi-Stream Generalised)
            // --------------------------------------------------------------------------
            // Parameters
            int streamsNumber = 4;            // 4 parallel virtual streams
            // Inter-stream operation:
            // 0: FPSR_INTER_SWITCH   (Time-division switching, O(1))
            // 1: FPSR_INTER_ADD_WRAP (Modulo addition / wavefolder)
            // 2: FPSR_INTER_AVERAGE  (Polyphonic mean)
            // 3: FPSR_INTER_RING_MOD (Bipolar 4-quadrant product, zero level decay)
            // 4: FPSR_INTER_MIN      (Envelope intersection / analog AND)
            // 5: FPSR_INTER_MAX      (Envelope union / analog OR)
            int inter_op = FPSR_INTER_RING_MOD; // Inter-stream operation (0: switch, 1: add, 2: average, 3: ring mod, 4: min, 5: max)
            // Waveform mode:
            // 0: FPSR_WAVE_ALL_SINE          - Pure Sine: all streams use the default unipolar sine LUT
            // 1: FPSR_WAVE_ALL_CUSTOM        - Pure Custom: all streams use the caller-provided custom LUT
            // 2: FPSR_WAVE_ALT_SINE_FIRST    - Ping-Pong: even stream = Sine, odd stream = Custom
            // 3: FPSR_WAVE_ALT_CUST_FIRST    - Ping-Pong: even stream = Custom, odd stream = Sine
            // 4: FPSR_WAVE_SPLIT_HALF        - Harmonic Split: lower half = Sine, upper half = Custom
            // 5: FPSR_WAVE_SOLO_LEAD         - Solo Lead: stream 0 = Custom, streams 1..N-1 = Sine
            // 6: FPSR_WAVE_MORPH_ASCEND      - Linear Gradient Morph: stream 0 (Sine) -> stream N-1 (Custom)
            // 7: FPSR_WAVE_MORPH_DESCEND     - Linear Gradient Morph: stream 0 (Custom) -> stream N-1 (Sine)
            // 8: FPSR_WAVE_MORPH_BELL        - Bell-Curve Morph: Custom concentrated in center streams
            // 9: FPSR_WAVE_STOCHASTIC_COIN   - Discrete Coin-Flip: deterministic 50/50 split via waveSeed
            // 10: FPSR_WAVE_STOCHASTIC_MORPH - Continuous Timbre Scatter: procedural mix ratio per stream
            int wave_mode = FPSR_WAVE_ALL_SINE; // Timbre mode (0: all sine, 1: all custom, 2: alt, ...)
            int64_t macroPeriod = 18;           // Switch interval (active when inter_op == 0)
            int64_t macroPeriodOffset = 0;      // Master switch clock phase offset
            double baseWaveFreq = 0.007;        // Base carrier wave frequency
            double freqMultMin = 1.0;           // Stream frequency multiplier floor
            double freqMultMax = 4.5;           // Stream frequency multiplier ceiling
            int64_t streamsBaseOffset = 24;     // Linear phase offset increment per stream
            int64_t phaseOffsetJitter = 16;     // Stochastic phase jitter bounds ([-16, +16])
            int64_t quantDurMin = 8;            // Minimum plateau hold duration
            int64_t quantDurMax = 17;           // Maximum plateau hold duration
            int quantLevelMin = 4;              // Minimum discrete quantization levels
            int quantLevelMax = 12;             // Maximum discrete quantization levels
            int64_t freqSeed = 101;             // Procedural seed for frequency spread
            int64_t phaseSeed = 202;            // Procedural seed for phase spread
            int64_t durSeed = 303;              // Procedural seed for duration spread
            int64_t waveSeed = 404;             // Procedural seed for stochastic wave stack phrasing
            int64_t valueSeedOffset = 0;        // Final spatial hash seed offset
            int finalRandSwitch = 1;            // 1 for hashed output, 0 for raw wave

            // Wavetable configuration: NULL for canonical sine (&FPSR_DEFAULT_SINE_WAVETABLE)
            const FPSR_Wavetable* custom_wt = NULL;
            
            // call to fpsr_qs_base for the current frame
            randVal = (float)fpsr_qs_base(
                (int64_t)frame, streamsNumber, inter_op, wave_mode, macroPeriod, macroPeriodOffset,
                baseWaveFreq, freqMultMin, freqMultMax, streamsBaseOffset,
                phaseOffsetJitter, quantDurMin, quantDurMax, quantLevelMin,
                quantLevelMax, freqSeed, phaseSeed, durSeed, waveSeed,
                valueSeedOffset, finalRandSwitch, custom_wt);
            
            // another call to fpsr_qs_base for the previous frame
            randVal_previous = (float)fpsr_qs_base(
                (int64_t)(frame - 1), streamsNumber, inter_op, wave_mode, macroPeriod, macroPeriodOffset,
                baseWaveFreq, freqMultMin, freqMultMax, streamsBaseOffset,
                phaseOffsetJitter, quantDurMin, quantDurMax, quantLevelMin,
                quantLevelMax, freqSeed, phaseSeed, durSeed, waveSeed,
                valueSeedOffset, finalRandSwitch, custom_wt);
            
            changed = 0; // Variable to track if the value has changed
            if (randVal != randVal_previous) {
                changed = 1; // Mark as changed if the value has changed from the previous frame
            }
        }        
        else if (algo == 3) {
            // --------------------------------------------------------------------------
            // Sample code to call the FPS-R:BD function (Bitwise Decode)
            // --------------------------------------------------------------------------
            // Parameters
            int64_t blockSize = 64;           // Size of the macro-rhythm in frames (must be > 0)
            int streamsNumber = 2;            // Number of parallel bitstreams to generate
            int64_t streamsOffset = 10;       // Frame seed offset added per stream index (k * streamsOffset)
            // Intra-stream operation (see FPSR_BdIntraOp):
            //   --- Static Operations (single stream, fixed shift) ---
            //   0: FPSR_BD_INTRA_NONE           - Bypass: raw bitstream unmodified
            //   1: FPSR_BD_INTRA_NOT            - Invert: bitwise NOT (~x) flips every bit
            //   2: FPSR_BD_INTRA_LSHIFT         - Static Left Shift: x << staticShiftAmount (zeros at LSB)
            //   3: FPSR_BD_INTRA_RSHIFT         - Static Right Shift: x >> staticShiftAmount (zeros at MSB)
            //   4: FPSR_BD_INTRA_ROTL           - Static Circular Left Rotation (MSB wraps to LSB)
            //   5: FPSR_BD_INTRA_ROTR           - Static Circular Right Rotation (LSB wraps to MSB)
            //   --- Dynamic Operations (stream pairs: even = payload data, odd = shift controller) ---
            //   6: FPSR_BD_INTRA_LSHIFT_DYNAMIC - Dynamic Left Shift: payload shifted left by controller chunk bits
            //   7: FPSR_BD_INTRA_RSHIFT_DYNAMIC - Dynamic Right Shift: payload shifted right by controller chunk bits
            //   8: FPSR_BD_INTRA_ROTL_DYNAMIC   - Dynamic Circular Left Rotation: payload rotated left by controller bits
            //   9: FPSR_BD_INTRA_ROTR_DYNAMIC   - Dynamic Circular Right Rotation: payload rotated right by controller bits
            int intraOp = FPSR_BD_INTRA_ROTL_DYNAMIC;
            int dynamicShiftBits = 6;         // Controller window bit-depth (clamped to [1, 6]; 6 = [0, 63] shift)
            int staticShiftAmount = 1;        // Fixed bit shift count for static shift/rotate ops (masked to [0, 63])
            // Inter-stream operation (see FPSR_BdInterOp):
            //   0: FPSR_BD_INTER_SWITCH - Time-Division Multiplexing: evaluates ONLY the active stream chosen by macroPeriod (O(1))
            //   1: FPSR_BD_INTER_XOR    - Modulo-2 parity sum across all streams (^). Default multi-stream mode
            //   2: FPSR_BD_INTER_OR     - Bitwise envelope union (|): high bit density / dense pulse clusters
            //   3: FPSR_BD_INTER_AND    - Bitwise envelope intersection (&): low bit density / sparse syncopated pulses
            int interOp = FPSR_BD_INTER_XOR;
            int64_t macroPeriod = 32;         // Switch interval in frames (active only when interOp == FPSR_BD_INTER_SWITCH / 0)
            int64_t macroPeriodOffset = 0;    // Master switch clock phase offset (active only when interOp == FPSR_BD_INTER_SWITCH / 0)
            int64_t valueSeedOffset = 78901;  // Spatial hash seed offset for final value decorrelation

            // call to fpsr_bd_base for the current frame
            randVal = (float)fpsr_bd_base(
                (int64_t)frame, blockSize, streamsNumber, streamsOffset,
                intraOp, dynamicShiftBits, staticShiftAmount,
                interOp, macroPeriod, macroPeriodOffset, valueSeedOffset
            );

            // another call to fpsr_bd_base for the previous frame
            randVal_previous = (float)fpsr_bd_base(
                (int64_t)(frame - 1), blockSize, streamsNumber, streamsOffset,
                intraOp, dynamicShiftBits, staticShiftAmount,
                interOp, macroPeriod, macroPeriodOffset, valueSeedOffset
            );

            changed = 0; // Variable to track if the value has changed
            if (randVal != randVal_previous) {
                changed = 1; // Mark as changed if the value has changed from the previous frame
            }
        }

        printf("Frame %d: randVal %f, randVal_previous %f, changed %d ", 
                frame, randVal, randVal_previous, changed);
        printf("%s\n", (changed ? "(jumped)" : ""));
    } // end of main for loop
    return 0;
}
