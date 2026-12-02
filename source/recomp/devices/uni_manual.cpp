#include "uni_manual.h"
#include "uni_probe.h"
#include "uni_resource_abi.h"
#include "uni_action_abi.h"
#include "uni_resource_gate_abi.h"
#include "uni_sec4_abi.h"
#include "uni_creation_abi.h"
#include "uni_creation_helper_abi.h"
#include "uni_extra_abi.h"
#include "uni_a029_context_abi.h"
#include "uni_a029_event_abi.h"
#include "uni_creation_update_abi.h"
#include "uni_creation_counter_abi.h"
#include "uni_parent_context_abi.h"
#include "uni_request_abi.h"
#include "versus.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <stdexcept>
#include <vector>

#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    std::fprintf(stderr, "unexpected C path into Sec4 bridge 0x8C079A54\n");
    std::abort();
}

namespace {

std::uint64_t extra_entries = 0, extra_returns = 0;
std::uint64_t reset_entries = 0, reset_returns = 0;
std::uint64_t pair_entries = 0, pair_returns = 0;
std::uint64_t scale256_entries = 0, scale256_returns = 0;
std::uint64_t raw_entries = 0, raw_returns = 0, flag4_entries = 0, flag4_returns = 0;
std::uint64_t relative_entries = 0, relative_returns = 0;
std::uint64_t aux_noop_entries = 0, aux_noop_returns = 0;
std::uint64_t aux_reset_entries = 0, aux_reset_returns = 0;
std::uint64_t a029_leaf_entries = 0, a029_leaf_returns = 0;
void report_a029_context_entries() {
    constexpr const char* names[]{"a029_context","a029_context_082616","a029_context_082664","a029_context_0829ac",
        "a029_context_0824b8","a029_context_0b1804","a029_context_079230","a029_context_08258c",
        "a029_context_076808","a029_context_078f80"};
    for(unsigned i=0;i<10;++i) std::fprintf(stderr,"kofxi C %s: entries=%llu returns=%llu\n",names[i],
        static_cast<unsigned long long>(kofxi::a029_context_counters.entries[i]),
        static_cast<unsigned long long>(kofxi::a029_context_counters.returns[i]));
    constexpr const char* motion_names[]{"a029_context_0844fc","a029_context_084142","a029_context_0840fa"};
    for(unsigned i=0;i<3;++i) std::fprintf(stderr,"kofxi C %s: entries=%llu returns=%llu\n",motion_names[i],
        static_cast<unsigned long long>(kofxi::a029_motion_counters.entries[i]),
        static_cast<unsigned long long>(kofxi::a029_motion_counters.returns[i]));
}
std::uint64_t a029_leaf_from_a029 = 0;
void report_a029_leaf_entries() {
    std::fprintf(stderr,"kofxi C a029_079230: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_leaf_entries),static_cast<unsigned long long>(a029_leaf_returns));
    std::fprintf(stderr,"kofxi C a029_079230 origin_a029=%llu expected_pr=8c099368\n",
        static_cast<unsigned long long>(a029_leaf_from_a029));
}

std::uint64_t a029_handler_entries = 0, a029_handler_returns = 0;
std::uint64_t a029_handler_from_dispatcher = 0;
void report_a029_handler_entries() {
    std::fprintf(stderr,"kofxi C a029_0c3b34: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_handler_entries),static_cast<unsigned long long>(a029_handler_returns));
    std::fprintf(stderr,"kofxi C a029_0c3b34 origin_dispatcher=%llu expected_pr=8c0c6482\n",
        static_cast<unsigned long long>(a029_handler_from_dispatcher));
}
std::uint64_t a029_dispatch_entries = 0, a029_dispatch_returns = 0;
std::uint64_t a029_dispatch_from_0824b8 = 0;
std::uint64_t a029_6200_entries = 0, a029_6200_returns = 0, a029_6200_from_dispatcher = 0;
std::uint64_t a029_62d6_entries = 0, a029_62d6_returns = 0, a029_62d6_from_handler = 0;
std::uint64_t a029_939b0_entries = 0, a029_939b0_returns = 0, a029_bf808_entries = 0, a029_bf808_returns = 0;
std::uint64_t a029_compose_entries = 0, a029_compose_returns = 0;
std::uint64_t a029_4ace_entries = 0, a029_4ace_returns = 0, a029_4c32_entries = 0, a029_4c32_returns = 0;
std::uint64_t a029_5588_entries = 0, a029_5588_returns = 0, a029_56f4_entries = 0, a029_56f4_returns = 0;
std::uint64_t a029_5854_entries = 0, a029_5854_returns = 0, a029_5b42_entries = 0, a029_5b42_returns = 0;
std::uint64_t a029_5c38_entries = 0, a029_5c38_returns = 0;
std::uint64_t a029_5238_entries = 0, a029_5238_returns = 0;
std::uint64_t a029_53e0_entries = 0, a029_53e0_returns = 0;
std::uint64_t a029_4f9c_entries = 0, a029_4f9c_returns = 0;
std::uint64_t a029_59e0_entries = 0, a029_59e0_returns = 0;
std::uint64_t a029_4d9c_entries = 0, a029_4d9c_returns = 0;
void report_a029_ec94_pair_entries() {
    std::fprintf(stderr,"kofxi C a029_0c4ace: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_4ace_entries),
        static_cast<unsigned long long>(a029_4ace_returns));
    std::fprintf(stderr,"kofxi C a029_0c4c32: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_4c32_entries),
        static_cast<unsigned long long>(a029_4c32_returns));
}
void report_a029_ec94_remaining_entries() {
    std::fprintf(stderr,"kofxi C a029_0c5588: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_5588_entries),
        static_cast<unsigned long long>(a029_5588_returns));
    std::fprintf(stderr,"kofxi C a029_0c56f4: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_56f4_entries),
        static_cast<unsigned long long>(a029_56f4_returns));
    std::fprintf(stderr,"kofxi C a029_0c5854: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_5854_entries),
        static_cast<unsigned long long>(a029_5854_returns));
    std::fprintf(stderr,"kofxi C a029_0c5b42: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_5b42_entries),
        static_cast<unsigned long long>(a029_5b42_returns));
    std::fprintf(stderr,"kofxi C a029_0c5c38: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_5c38_entries),
        static_cast<unsigned long long>(a029_5c38_returns));
}
void report_a029_ec94_bcde_entries() {
    std::fprintf(stderr,"kofxi C a029_0c5238: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_5238_entries),
        static_cast<unsigned long long>(a029_5238_returns));
    std::fprintf(stderr,"kofxi C a029_0c53e0: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_53e0_entries),
        static_cast<unsigned long long>(a029_53e0_returns));
    std::fprintf(stderr,"kofxi C a029_0c4f9c: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_4f9c_entries),
        static_cast<unsigned long long>(a029_4f9c_returns));
    std::fprintf(stderr,"kofxi C a029_0c59e0: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_59e0_entries),
        static_cast<unsigned long long>(a029_59e0_returns));
    std::fprintf(stderr,"kofxi C a029_0c4d9c: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_4d9c_entries),
        static_cast<unsigned long long>(a029_4d9c_returns));
}
void report_a029_939b0_entries() {
    std::fprintf(stderr,"kofxi C a029_0939b0: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_939b0_entries),
        static_cast<unsigned long long>(a029_939b0_returns));
}
void report_a029_bf808_entries() {
    std::fprintf(stderr,"kofxi C a029_0bf808: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_bf808_entries),
        static_cast<unsigned long long>(a029_bf808_returns));
}
void report_a029_callees_compose_entries() {
    std::fprintf(stderr,"kofxi C a029_callees_compose: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_compose_entries),
        static_cast<unsigned long long>(a029_compose_returns));
}
void report_a029_62d6_entries() {
    std::fprintf(stderr,"kofxi C a029_0c62d6: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_62d6_entries),
        static_cast<unsigned long long>(a029_62d6_returns));
    std::fprintf(stderr,"kofxi C a029_0c62d6 origin_0c3b34=%llu expected_pr=8c0c3ec4/8c0c3ed4\n",
        static_cast<unsigned long long>(a029_62d6_from_handler));
}
void report_a029_6200_entries() {
    std::fprintf(stderr,"kofxi C a029_0c6200: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_6200_entries),
        static_cast<unsigned long long>(a029_6200_returns));
    std::fprintf(stderr,"kofxi C a029_0c6200 origin_dispatcher=%llu expected_pr=8c0c6400\n",
        static_cast<unsigned long long>(a029_6200_from_dispatcher));
}
void report_a029_dispatch_entries() {
    std::fprintf(stderr,"kofxi C a029_0c6338: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(a029_dispatch_entries),static_cast<unsigned long long>(a029_dispatch_returns));
    std::fprintf(stderr,"kofxi C a029_0c6338 origin_0824b8=%llu expected_pr=8c0824f0\n",
        static_cast<unsigned long long>(a029_dispatch_from_0824b8));
}
void call_a029_leaf_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_leaf_entries;
    if(c.pr==0x8c099368u)++a029_leaf_from_a029;
    kofxi::call_a029_079230(c,m); ++a029_leaf_returns;
}
void call_a029_handler_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_handler_entries;
    if(c.pr==0x8c0c6482u)++a029_handler_from_dispatcher;
    kofxi::call_a029_0c3b34(c,m); ++a029_handler_returns;
}
void call_a029_dispatch_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_dispatch_entries;
    if(c.pr==0x8c0824f0u)++a029_dispatch_from_0824b8;
    kofxi::call_a029_0c6338(c,m); ++a029_dispatch_returns;
}
void call_a029_6200_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_6200_entries;
    if(c.pr==0x8c0c6400u)++a029_6200_from_dispatcher;
    kofxi::call_a029_0c6200(c,m); ++a029_6200_returns;
}
void call_a029_62d6_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_62d6_entries;
    if(c.pr==0x8c0c3ec4u || c.pr==0x8c0c3ed4u)++a029_62d6_from_handler;
    kofxi::call_a029_0c62d6(c,m); ++a029_62d6_returns;
}
void call_a029_939b0_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_939b0_entries; kofxi::call_a029_0939b0(c,m); ++a029_939b0_returns;
}
void call_a029_bf808_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_bf808_entries; kofxi::call_a029_0bf808(c,m); ++a029_bf808_returns;
}
void call_a029_bf2b8_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_0bf2b8(c,m); ++a029_compose_returns;
}
void call_a029_0825e4_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_0825e4(c,m); ++a029_compose_returns;
}
void call_a029_0bca62_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_0bca62(c,m); ++a029_compose_returns;
}
void call_a029_0b1788_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_0b1788(c,m); ++a029_compose_returns;
}
void call_a029_0b16d4_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_0b16d4(c,m); ++a029_compose_returns;
}
void call_a029_08d170_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_compose_entries; kofxi::call_a029_08d170(c,m); ++a029_compose_returns;
}
void call_a029_4ace_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_4ace_entries; kofxi::call_a029_0c4ace(c,m); ++a029_4ace_returns;
}
void call_a029_4c32_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_4c32_entries; kofxi::call_a029_0c4c32(c,m); ++a029_4c32_returns;
}
void call_a029_5588_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_5588_entries; kofxi::call_a029_0c5588(c,m); ++a029_5588_returns;
}
void call_a029_56f4_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_56f4_entries; kofxi::call_a029_0c56f4(c,m); ++a029_56f4_returns;
}
void call_a029_5854_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_5854_entries; kofxi::call_a029_0c5854(c,m); ++a029_5854_returns;
}
void call_a029_5b42_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_5b42_entries; kofxi::call_a029_0c5b42(c,m); ++a029_5b42_returns;
}
void call_a029_5c38_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_5c38_entries; kofxi::call_a029_0c5c38(c,m); ++a029_5c38_returns;
}
void call_a029_5238_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_5238_entries; kofxi::call_a029_0c5238(c,m); ++a029_5238_returns;
}
void call_a029_53e0_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_53e0_entries; kofxi::call_a029_0c53e0(c,m); ++a029_53e0_returns;
}
void call_a029_4f9c_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_4f9c_entries; kofxi::call_a029_0c4f9c(c,m); ++a029_4f9c_returns;
}
void call_a029_59e0_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_59e0_entries; kofxi::call_a029_0c59e0(c,m); ++a029_59e0_returns;
}
void call_a029_4d9c_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_4d9c_entries; kofxi::call_a029_0c4d9c(c,m); ++a029_4d9c_returns;
}
// Runtime integration of the transitive 08258C -> 0A2060 composition: the queue
// override routes its own dispatcher call site to the C dispatcher body. The
// reported dispatcher entries are evidence of effective composition, not of an
// empty queue; the emitted route is untouched and the original internal resume
// is retained.
void report_a029_event_dispatch_entries() {
    std::fprintf(stderr,"kofxi C a029_context_08258c: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(kofxi::a029_context_counters.entries[7]),
        static_cast<unsigned long long>(kofxi::a029_context_counters.returns[7]));
    std::fprintf(stderr,"kofxi C a029_event_dispatch: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(kofxi::a029_event_counters.entries),
        static_cast<unsigned long long>(kofxi::a029_event_counters.returns));
    std::fprintf(stderr,"kofxi C a029_event_dispatch origin_08258c=%llu expected_pr=8c0825ba\n",
        static_cast<unsigned long long>(kofxi::a029_event_counters.from_08258c));
}

void report_aux_noop_entries() {
    std::fprintf(stderr,"kofxi C extra_aux_noop: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(aux_noop_entries),static_cast<unsigned long long>(aux_noop_returns));
}
void report_aux_reset_entries() {
    std::fprintf(stderr,"kofxi C extra_aux_reset_float1: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(aux_reset_entries),static_cast<unsigned long long>(aux_reset_returns));
}
void call_extra_aux_noop_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++aux_noop_entries;kofxi::call_extra_aux_noop(c,m);++aux_noop_returns;
}
void call_extra_aux_reset_float1_logged(dream::sh4::Ctx& c,dream::Memory& m) {
    ++aux_reset_entries;kofxi::call_extra_aux_reset_float1(c,m);++aux_reset_returns;
}
void report_relative_entries() {
    std::fprintf(stderr, "kofxi C extra_scaled_pair_relative: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(relative_entries), static_cast<unsigned long long>(relative_returns));
}
void call_extra_scaled_pair_relative_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++relative_entries; kofxi::call_extra_scaled_pair_relative(c, m); ++relative_returns;
}
void report_raw_entries() {
    std::fprintf(stderr, "kofxi C extra_raw_channel16: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(raw_entries), static_cast<unsigned long long>(raw_returns));
}
void call_extra_raw_channel16_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++raw_entries; kofxi::call_extra_raw_channel16(c, m); ++raw_returns;
}
void report_flag4_entries() {
    std::fprintf(stderr, "kofxi C extra_flag4_channel16: entries=%llu returns=%llu\n",
        static_cast<unsigned long long>(flag4_entries), static_cast<unsigned long long>(flag4_returns));
}
void call_extra_flag4_channel16_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++flag4_entries; kofxi::call_extra_flag4_channel16(c, m); ++flag4_returns;
}
void report_scale256_entries() {
    std::fprintf(stderr, "kofxi C extra_scaled_channel256: entries=%llu returns=%llu\n",
                 static_cast<unsigned long long>(scale256_entries),
                 static_cast<unsigned long long>(scale256_returns));
}
void call_extra_scaled_channel256_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++scale256_entries;
    kofxi::call_extra_scaled_channel256(c, m);
    ++scale256_returns;
}
void report_pair_entries() {
    std::fprintf(stderr, "kofxi C extra_scaled_pair16: entries=%llu returns=%llu\n",
                 static_cast<unsigned long long>(pair_entries),
                 static_cast<unsigned long long>(pair_returns));
}
void call_extra_scaled_pair16_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++pair_entries;
    kofxi::call_extra_scaled_pair16(c, m);
    ++pair_returns;
}
void report_reset_entries() {
    std::fprintf(stderr, "kofxi C extra_reset_channel: entries=%llu returns=%llu\n",
                 static_cast<unsigned long long>(reset_entries),
                 static_cast<unsigned long long>(reset_returns));
}
void call_extra_reset_channel_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++reset_entries;
    kofxi::call_extra_reset_channel(c, m);
    ++reset_returns;
}
void report_extra_entries() {
    std::fprintf(stderr, "kofxi C extra_scaled_channel16: entries=%llu returns=%llu\n",
                 static_cast<unsigned long long>(extra_entries),
                 static_cast<unsigned long long>(extra_returns));
}
void call_extra_scaled_channel16_logged(dream::sh4::Ctx& c, dream::Memory& m) {
    ++extra_entries;
    kofxi::call_extra_scaled_channel16(c, m);
    ++extra_returns;
}
// R03 extended trace: the six observed dispatch targets that previously had no
// override. One counter pair per handler; entries are evidence of effective
// composition, not of a fixed count.
std::uint64_t observed_dispatch_entries[6] = {0, 0, 0, 0, 0, 0};
std::uint64_t observed_dispatch_returns[6] = {0, 0, 0, 0, 0, 0};
void report_observed_dispatch_entries() {
    constexpr const char* names[]{"uni_extra_noop", "uni_sec10_record_nop",
        "uni_sec10_record_type0_w0", "uni_sec10_record_type2_w0",
        "uni_sec10_record_type2_w2", "uni_sec10_record_type2_w4"};
    for (unsigned i = 0; i < 6; ++i)
        std::fprintf(stderr, "kofxi C %s: entries=%llu returns=%llu\n", names[i],
            static_cast<unsigned long long>(observed_dispatch_entries[i]),
            static_cast<unsigned long long>(observed_dispatch_returns[i]));
}
void ensure_observed_dispatch_report() {
    static bool registered = false;
    if (!registered) { std::atexit(report_observed_dispatch_entries); registered = true; }
}
void call_observed_dispatch_0(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[0]; kofxi::call_extra_noop_observed(c, m);
    ++observed_dispatch_returns[0];
}
void call_observed_dispatch_1(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[1]; kofxi::call_sec10_record_nop_observed(c, m);
    ++observed_dispatch_returns[1];
}
void call_observed_dispatch_2(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[2]; kofxi::call_sec10_record_type0_w0(c, m);
    ++observed_dispatch_returns[2];
}
void call_observed_dispatch_3(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[3]; kofxi::call_sec10_record_type2_w0(c, m);
    ++observed_dispatch_returns[3];
}
void call_observed_dispatch_4(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[4]; kofxi::call_sec10_record_type2_w2(c, m);
    ++observed_dispatch_returns[4];
}
void call_observed_dispatch_5(dream::sh4::Ctx& c, dream::Memory& m) {
    ++observed_dispatch_entries[5]; kofxi::call_sec10_record_type2_w4(c, m);
    ++observed_dispatch_returns[5];
}

void call_team_resource_raw_logged(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    kofxi::call_team_resource_raw(ctx, memory);
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c0a5a50 uni_team_resource_raw\n");
        reported = true;
    }
}

void call_action_classification_logged(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    kofxi::call_action_classification_isolated(ctx, memory, true);
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c0b6388 uni_action_classification\n");
        reported = true;
    }
}

void call_cancel_classification_logged(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    kofxi::call_cancel_classification(ctx, memory, true);
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c07ee94 uni_action_cancel_classification\n");
        reported = true;
    }
}

void call_command_resources_logged(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    kofxi::call_command_resources_available(ctx, memory, true);
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c07e94c uni_command_resources_available\n");
        reported = true;
    }
}

constexpr std::uint32_t kNormalAttackIsFar = 0x8C07FF10u;
constexpr std::uint32_t kRecordContactPair = 0x8C0B4C86u;
constexpr std::uint32_t kCombatScaledParameter = 0x8C0A500Cu;
constexpr std::uint32_t kCombatReceiverScale = 0x8C0A522Cu;
constexpr std::uint32_t kCombatDamageBucketScale = 0x8C0A52CAu;
constexpr std::uint32_t kCombatComputeDamageEffect = 0x8C0A5378u;
constexpr std::uint32_t kInputActionSelector = 0x8C0A4410u;
constexpr std::uint32_t kActionCandidatePendingF2 = 0x8C07794Cu;
constexpr std::uint32_t kActionCandidatePendingF4 = 0x8C07799Cu;
constexpr std::uint32_t kActionCandidateInput = 0x8C077A44u;
constexpr std::uint32_t kActionCandidateInputD10 = 0x8C077A9Cu;
constexpr std::uint32_t kActionCandidateInputA6C = 0x8C0779ECu;
constexpr std::uint32_t kActionCandidateInputCD0 = 0x8C077BFCu;
constexpr std::uint32_t kActionCandidateInput842 = 0x8C077C4Eu;
constexpr std::uint32_t kActionCandidateInputDD0 = 0x8C077D82u;
constexpr std::uint32_t kActionCandidateInputStateFlags = 0x8C077B92u;
constexpr std::uint32_t kActionCandidateInput0034 = 0x8C077D12u;
constexpr std::uint32_t kActionCandidateInputFFD8 = 0x8C077CB6u;
constexpr std::uint32_t kActionCandidateState94 = 0x8C077AF4u;
constexpr std::uint32_t kActionCandidateInput078768 = 0x8C078768u;
bool s_reported_entry = false;
bool s_captured_scaled_parameter_entry = false;
bool s_captured_receiver_scale_entry = false;
bool s_captured_damage_bucket_entry = false;

void capture_scaled_parameter_entry(dream::sh4::Ctx& ctx, dream::mem::DcMemory& dc) {
    const char* path = std::getenv("KOFXI_C_ENTRY_CAPTURE");
    if (!path || !*path || s_captured_scaled_parameter_entry)
        return;
    const std::string base(path);
    std::ofstream ram(base + ".ram", std::ios::binary);
    ram.write(reinterpret_cast<const char*>(dc.ram()), dream::mem::DcMemory::kRamSize);
    if (!ram) throw std::runtime_error("failed to capture C entry RAM");
    std::ofstream json(base + ".json");
    json << "{\n  \"function_entry\": " << kCombatScaledParameter
         << ",\n  \"entry_sp\": " << ctx.r[15]
         << ",\n  \"context\": {\n    \"r\": [";
    for (unsigned i = 0; i < 16; ++i) json << (i ? ", " : "") << ctx.r[i];
    json << "],\n    \"pr\": " << ctx.pr
         << ",\n    \"r4\": " << ctx.r[4] << ",\n    \"r5\": " << ctx.r[5]
         << ",\n    \"r6\": " << ctx.r[6] << ",\n    \"r7\": " << ctx.r[7]
         << "\n  }\n}\n";
    if (!json) throw std::runtime_error("failed to capture C entry context");
    s_captured_scaled_parameter_entry = true;
}

void capture_receiver_scale_entry(dream::sh4::Ctx& ctx, dream::mem::DcMemory& dc) {
    const char* path = std::getenv("KOFXI_COMBAT_SCALE_ENTRY_CAPTURE");
    if (!path || !*path || s_captured_receiver_scale_entry)
        return;
    const std::string base(path);
    std::ofstream ram(base + ".ram", std::ios::binary);
    ram.write(reinterpret_cast<const char*>(dc.ram()), dream::mem::DcMemory::kRamSize);
    if (!ram) throw std::runtime_error("failed to capture receiver-scale entry RAM");
    std::ofstream json(base + ".json");
    json << "{\n  \"function_entry\": " << kCombatReceiverScale
         << ",\n  \"entry_sp\": " << ctx.r[15]
         << ",\n  \"pr\": " << ctx.pr << ",\n  \"context\": {\n    \"r\": [";
    for (unsigned i = 0; i < 16; ++i) json << (i ? ", " : "") << ctx.r[i];
    json << "],\n    \"fpscr\": " << ctx.fpscr << "\n  }\n}\n";
    if (!json) throw std::runtime_error("failed to capture receiver-scale entry context");
    s_captured_receiver_scale_entry = true;
}

void capture_damage_bucket_entry(dream::sh4::Ctx& ctx, dream::mem::DcMemory& dc) {
    const char* path = std::getenv("KOFXI_COMBAT_BUCKET_ENTRY_CAPTURE");
    if (!path || !*path || s_captured_damage_bucket_entry)
        return;
    const std::string base(path);
    std::ofstream ram(base + ".ram", std::ios::binary);
    ram.write(reinterpret_cast<const char*>(dc.ram()), dream::mem::DcMemory::kRamSize);
    if (!ram) throw std::runtime_error("failed to capture damage-bucket entry RAM");
    std::ofstream json(base + ".json");
    json << "{\n  \"function_entry\": " << kCombatDamageBucketScale
         << ",\n  \"entry_sp\": " << ctx.r[15]
         << ",\n  \"pr\": " << ctx.pr << ",\n  \"context\": {\n    \"r\": [";
    for (unsigned i = 0; i < 16; ++i) json << (i ? ", " : "") << ctx.r[i];
    json << "],\n    \"fpscr\": " << ctx.fpscr << "\n  }\n}\n";
    if (!json) throw std::runtime_error("failed to capture damage-bucket entry context");
    s_captured_damage_bucket_entry = true;
}

void call_normal_attack_is_far(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    ctx.r[0] = uni_normal_attack_is_far(ctx.r[4], ctx.r[5]);
    // Account for 0x8C07FF10 and its inlined guest helpers. Button tests
    // have ordered priority; the opponent-side helper has three paths.
    const auto buttons = ctx.r[5] & 0xFFFFu;
    const auto descriptor = dc.read32(ctx.r[4] + 0xDCu);
    const auto side = (descriptor >> 2u) & 3u;
    const auto selector = dc.read16(ctx.r[4] + 0xEAu) & 0xFFu;
    const auto parameters = uni_select_external_parameters(selector);
    const auto parameter_cost = parameters == 0u ? 41u :
        (dc.read16(parameters + 10u) == 0xFFFFu ? 54u : 57u);
    const auto button_cost = (buttons & 0x100u) ? 10u :
        (buttons & 0x200u) ? 16u : (buttons & 0x400u) ? 22u :
        (buttons & 0x800u) ? 28u : 27u;
    const auto distance_cost = side == 0u ? 97u : (side == 1u ? 99u : 100u);
    ctx.cycles += 39u + parameter_cost + button_cost + distance_cost +
        (ctx.r[0] == 0u ? 1u : 0u);
    if (!s_reported_entry) {
        std::fprintf(stderr,
                     "kofxi C override entered: 0x%08x uni_normal_attack_is_far\n",
                     kNormalAttackIsFar);
        s_reported_entry = true;
    }
}

void call_record_contact_pair(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    // Capture the branch inputs before the lift marks either queue busy.
    const auto attack_object = dc.read32(0x8C35A9A8u);
    const auto defense_object = dc.read32(0x8C35A9D8u);
    const bool queue_busy = (dc.read8(dc.read32(0x8C35A9BCu) + 72u) & 1u) != 0u;
    const auto facing_cost = ((dc.read8(attack_object + 0x8Cu) & 2u) ? 1u : 0u) +
        ((dc.read8(defense_object + 0x8Cu) & 2u) ? 1u : 0u);
    ctx.r[0] = uni_record_contact_pair(ctx.r[4], ctx.r[5]);
    ctx.cycles += (queue_busy ? 94u : 126u) + facing_cost;
    kofxi_versus_record_manual_contact(dc.ram(), ctx.r[4], ctx.r[5]);
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_record_contact_pair\n",
                 kRecordContactPair);
}

void call_combat_scaled_parameter(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    capture_scaled_parameter_entry(ctx, dc);
    hal_mem_set_ram(dc.ram());
    const auto cycles = uni_combat_scaled_parameter_cycles(ctx.r[4], ctx.r[5], ctx.r[7]);
    ctx.r[0] = uni_combat_scaled_parameter(ctx.r[4], ctx.r[5], ctx.r[6], ctx.r[7]);
    ctx.cycles += cycles;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_combat_scaled_parameter\n",
                 kCombatScaledParameter);
}

void call_combat_receiver_scale(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    capture_receiver_scale_entry(ctx, dc);
    hal_mem_set_ram(dc.ram());
    const auto cycles = uni_combat_receiver_scale_cycles(ctx.r[4], ctx.r[5], ctx.r[6]);
    ctx.fr[0] = uni_combat_receiver_scale(ctx.r[4], ctx.r[5], ctx.r[6]);
    ctx.cycles += cycles;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_combat_receiver_scale\n",
                 kCombatReceiverScale);
}

void call_combat_damage_bucket_scale(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    capture_damage_bucket_entry(ctx, dc);
    hal_mem_set_ram(dc.ram());
    const auto cycles = uni_combat_damage_bucket_scale_cycles(ctx.r[4]);
    ctx.fr[0] = uni_combat_damage_bucket_scale(ctx.r[4]);
    ctx.cycles += cycles;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_combat_damage_bucket_scale\n",
                 kCombatDamageBucketScale);
}

void call_combat_compute_damage_effect(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    const std::uint32_t sp = ctx.r[15];
    hal_mem_set_ram(dc.ram());
    std::uint32_t cycles = 0;
    const bool trace_damage = std::getenv("KOFXI_C_DAMAGE_TRACE") != nullptr;
    const auto random_before = trace_damage ? hal_mem_read32(0x8C1327ECu) : 0u;
    ctx.r[0] = static_cast<std::uint32_t>(uni_combat_compute_damage_effect_timed(
        ctx.r[4], ctx.r[5], ctx.r[6], ctx.r[7], dc.read32(sp), dc.read32(sp + 4u),
        dc.read32(sp + 8u), dc.read32(sp + 12u), &cycles));
    if (trace_damage) {
        // These helpers only read parameter tables; the calculator changed RNG
        // but did not change those tables. Keep diagnostics out of the C lift.
        const auto parameter = dc.read32(sp);
        const auto index = dc.read32(sp + 8u);
        const auto base = static_cast<std::int16_t>(uni_combat_scaled_parameter(
            parameter, dc.read32(sp + 4u), index, dc.read32(sp + 12u)));
        const auto packed = hal_mem_read16(uni_resolve_external_parameter(ctx.r[5], 1u));
        const auto parameter_byte = (ctx.r[4] & 0x100u) ? packed >> 8 : packed & 0xFFu;
        const float receiver_scale = uni_combat_receiver_scale(ctx.r[7], parameter, index);
        const float bucket_scale = uni_combat_damage_bucket_scale(ctx.r[4]);
        std::uint32_t receiver_bits, bucket_bits;
        std::memcpy(&receiver_bits, &receiver_scale, sizeof receiver_bits);
        std::memcpy(&bucket_bits, &bucket_scale, sizeof bucket_bits);
        // Los dos factores por receptor, con su valor crudo: la clase (el
        // byte 0 del bloque del receptor) y el valor del bucket (la palabra
        // de la tabla de receptores).  Sin ellos no se puede comparar con
        // el original, donde la escala si llega a ser distinta de 1.0.
        const auto receiver_class = (ctx.r[7] & 0x0Cu) >> 2u;
        const auto parameter_class = hal_mem_read8(0x8C27CBABu + receiver_class * 0x1F8u);
        const auto bucket_group = (ctx.r[4] & 0x30u) >> 4u;
        const auto bucket_raw = static_cast<std::int16_t>(
            hal_mem_read16(0x8C27CCA0u + receiver_class * 0x1F8u + bucket_group * 32u + 8u));
        std::fprintf(stderr,
            "kofxi damage components: base=%d parameter_byte=%u "
            "receiver_scale_bits=%u bucket_scale_bits=%u "
            "receiver_class=%u parameter_class=%u bucket_group=%u bucket_raw=%d\n",
            static_cast<int>(base), static_cast<unsigned>(parameter_byte),
            receiver_bits, bucket_bits, receiver_class, parameter_class,
            bucket_group, static_cast<int>(bucket_raw));
        std::fprintf(stderr,
            "kofxi damage trace: selector=%u flags=%u record=%u receiver=%u "
            "parameter=%u parameter_flags=%u record_index=%u category=%u "
            "rng_before=%u rng_after=%u effect=%d cycles=%u\n",
            ctx.r[4], ctx.r[5], ctx.r[6], ctx.r[7], dc.read32(sp),
            dc.read32(sp + 4u), dc.read32(sp + 8u), dc.read32(sp + 12u),
            random_before, hal_mem_read32(0x8C1327ECu),
            static_cast<std::int32_t>(ctx.r[0]), cycles);
    }
    ctx.cycles += cycles;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_combat_compute_damage_effect\n",
                 kCombatComputeDamageEffect);
}

struct ActionCandidateContext {
    // Device accesses advance against System::ctx.cycles. Guest callbacks
    // must therefore run on the live context, not an independently timed copy.
    dream::sh4::Ctx& callback_ctx;
    dream::Memory* memory;
    unsigned resolved_state_count = 0u;
    std::uint8_t first_state_flags = 0u;
    std::uint8_t last_state_flags = 0u;
    std::uint32_t last_resolved_state = 0u;
    std::uint32_t timed_leaf_address = 0u;
    std::uint32_t charged_prefix_cycles = 0u;
    std::uint32_t last_callback_target = 0u;
};

std::uint32_t invoke_action_candidate(void* opaque, std::uint32_t target,
                                     std::uint32_t actor, std::uint32_t callback_sp,
                                     std::uint32_t return_pc) {
    auto& call = *static_cast<ActionCandidateContext*>(opaque);
    if (call.timed_leaf_address == kInputActionSelector && return_pc == 0x8C0A4470u) {
        const auto count = hal_mem_read32(callback_sp + 4u);
        // The measured entry gaps include the nine-cycle accepted epilogue.
        // Only 33/40/39 cycles precede the first call (6/8/21 entries).
        const auto prefix = call.charged_prefix_cycles == 0u
            ? (count == 6u ? 33u : (count == 8u ? 40u : 39u)) : 23u;
        call.callback_ctx.cycles += prefix;
        call.charged_prefix_cycles += prefix;
    }
    // Charge the blocks that precede each state lookup before entering guest.
    // 077AF4: 9 cycles to B06, then 4 + 9 cycles to BA4 via 077B92.
    // Standalone 077B92: 9 cycles to BA4. Deduct these from the final gap.
    if (target == 0x8C0A36EAu) {
        const std::uint32_t prefix = call.timed_leaf_address == kActionCandidateState94
            ? (return_pc == 0x8C077B06u ? 9u :
               (return_pc == 0x8C077BA4u ? 13u : 0u))
            : (call.timed_leaf_address == kActionCandidateInputStateFlags &&
               return_pc == 0x8C077BA4u ? 9u : 0u);
        call.callback_ctx.cycles += prefix;
        call.charged_prefix_cycles += prefix;
    }
    call.callback_ctx.r[15] = callback_sp;
    call.callback_ctx.r[0] = target;
    call.callback_ctx.r[1] = hal_mem_read8(hal_mem_read32(0x8C0A44A8u));
    call.callback_ctx.r[2] = hal_mem_read32(callback_sp);
    call.callback_ctx.r[3] = hal_mem_read32(0x8C0A44A8u);
    call.callback_ctx.r[4] = actor;
    call.callback_ctx.pr = return_pc;
    call.callback_ctx.pc = target;
    dream::sh4::run_guest(call.callback_ctx, *call.memory, target);
    call.last_callback_target = target;
    if (target == 0x8C0A36EAu) {
        auto& dc = static_cast<dream::mem::DcMemory&>(*call.memory);
        call.last_resolved_state = call.callback_ctx.r[0];
        call.last_state_flags = dc.read8(call.callback_ctx.r[0] + 0x16u);
        if (call.resolved_state_count++ == 0u)
            call.first_state_flags = call.last_state_flags;
    }
    return call.callback_ctx.r[0];
}

std::uint32_t invoke_action_candidate_nested(void* opaque, std::uint32_t target,
    std::uint32_t actor, std::uint32_t callback_sp, std::uint32_t return_pc,
    std::uint32_t r0, std::uint32_t r1, std::uint32_t r2, std::uint32_t r3) {
    auto& call = *static_cast<ActionCandidateContext*>(opaque);
    const auto leaf = call.timed_leaf_address;
    if (leaf == kActionCandidateInput || leaf == kActionCandidateInputD10 ||
        leaf == kActionCandidateInputA6C || leaf == kActionCandidateInputCD0 ||
        leaf == kActionCandidateInput842 || leaf == kActionCandidateInputDD0 ||
        leaf == kActionCandidateInput0034 || leaf == kActionCandidateInputFFD8) {
        const std::uint32_t prefix = leaf == kActionCandidateInput0034 ? 20u : 14u;
        call.callback_ctx.cycles += prefix;
        call.charged_prefix_cycles += prefix;
    }
    call.callback_ctx.r[15] = callback_sp;
    call.callback_ctx.r[0] = r0;
    call.callback_ctx.r[1] = r1;
    call.callback_ctx.r[2] = r2;
    call.callback_ctx.r[3] = r3;
    call.callback_ctx.r[4] = actor;
    call.callback_ctx.pr = return_pc;
    call.callback_ctx.pc = target;
    dream::sh4::run_guest(call.callback_ctx, *call.memory, target);
    call.last_callback_target = target;
    return call.callback_ctx.r[0];
}

std::uint32_t invoke_action_candidate_action(void* opaque, std::uint32_t target,
    std::uint32_t actor, std::uint32_t callback_sp, std::uint32_t return_pc,
    std::uint32_t r0, std::uint32_t r1, std::uint32_t r2, std::uint32_t r3,
    std::uint32_t r5, std::uint32_t r6, std::uint32_t r7) {
    auto& call = *static_cast<ActionCandidateContext*>(opaque);
    call.callback_ctx.r[15] = callback_sp;
    call.callback_ctx.r[0] = r0;
    call.callback_ctx.r[1] = r1;
    call.callback_ctx.r[2] = r2;
    call.callback_ctx.r[3] = r3;
    call.callback_ctx.r[4] = actor;
    call.callback_ctx.r[5] = r5;
    call.callback_ctx.r[6] = r6;
    call.callback_ctx.r[7] = r7;
    call.callback_ctx.pr = return_pc;
    call.callback_ctx.pc = target;
    dream::sh4::run_guest(call.callback_ctx, *call.memory, target);
    call.last_callback_target = target;
    return call.callback_ctx.r[0];
}

void call_select_input_action(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    const std::uint32_t entry_sp = ctx.r[15];
    const std::uint32_t entry_pr = ctx.pr;
    const std::uint32_t frame_sp = entry_sp - 24u;
    hal_mem_set_ram(dc.ram());
    // The lifted body writes the original prologue slots and callback locals.
    ActionCandidateContext callback{ctx, &memory};
    callback.timed_leaf_address = kInputActionSelector;
    const UniActionCandidateCalls calls{invoke_action_candidate, &callback,
        invoke_action_candidate_nested, invoke_action_candidate_action};
    ctx.r[0] = static_cast<std::uint32_t>(uni_select_input_action(
        ctx.r[4], frame_sp, ctx.pr, &calls));
    if (ctx.r[0] != 0xFFFFFFFFu) {
        for (unsigned reg = 1u; reg != 15u; ++reg)
            ctx.r[reg] = callback.callback_ctx.r[reg];
    }
    // Preserve guest callback progress and account for dispatcher work.
    const std::uint32_t candidate_count = dc.read32(frame_sp + 4u);
    const std::uint32_t selector_byte = dc.read32(0x8C0A44A8u);
    const std::uint32_t last_candidate = dc.read8(selector_byte);
    const std::uint32_t dispatcher_entry_cost = candidate_count == 6u ? 42u :
        (candidate_count == 8u ? 49u : 48u);
    const std::uint32_t dispatcher_cycle_gap = dispatcher_entry_cost +
        last_candidate * 23u + (ctx.r[0] == 0xFFFFFFFFu ? 8u : 0u);
    ctx.cycles = callback.callback_ctx.cycles + dispatcher_cycle_gap -
        callback.charged_prefix_cycles;
    ctx.t = ctx.r[0] == 0xFFFFFFFFu;
    if (ctx.r[0] == 0xFFFFFFFFu) {
        // The SH-4 loop's exhausted path increments its index to count, then
        // loads count into both r1 and r2 before returning; r3 is also count.
        const std::uint32_t count = dc.read32(frame_sp + 4u);
        ctx.r[1] = count;
        ctx.r[2] = count;
        ctx.r[3] = count;
    }
    // Nested guest predicates leave their return PC and local SP in the shared
    // context. The original selector restores its own PR and stack on return.
    ctx.r[15] = entry_sp;
    ctx.pr = entry_pr;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_select_input_action\n",
                 kInputActionSelector);
}

void call_action_candidate_pending_f2(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    const std::uint32_t actor = ctx.r[4];
    const std::uint32_t flags = dc.read32(actor + 0x494u);
    const std::uint16_t pending = dc.read16(actor + 0xF2u);
    ctx.r[0] = static_cast<std::uint32_t>(
        uni_action_candidate_consume_pending_f2(actor));
    ctx.cycles += (flags & 0x08000000u) != 0u ? 13u :
        (pending == 0xFFFFu ? 20u : 26u);
    if ((flags & 0x08000000u) == 0u) {
        ctx.r[1] = pending == 0xFFFFu ? 0x0000FFFFu : 0xF2u;
        ctx.r[2] = 0x0000FFFFu;
        ctx.r[3] = pending == 0xFFFFu ? 0x08000000u : actor;
    } else {
        ctx.r[1] = actor;
        ctx.r[2] = flags;
        ctx.r[3] = 0x08000000u;
    }
    std::fprintf(stderr,
        "kofxi C override entered: 0x%08x uni_action_candidate_consume_pending_f2\n",
        kActionCandidatePendingF2);
}

void call_action_candidate_pending_f4(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    const std::uint32_t actor = ctx.r[4];
    const std::uint32_t flags = dc.read32(actor + 0x494u);
    const std::uint16_t pending = dc.read16(actor + 0xF4u);
    ctx.r[0] = static_cast<std::uint32_t>(
        uni_action_candidate_consume_pending_f4(actor));
    ctx.cycles += (flags & 0x08000000u) != 0u ? 13u :
        (pending == 0xFFFFu ? 20u : 26u);
    if ((flags & 0x08000000u) == 0u) {
        ctx.r[1] = pending == 0xFFFFu ? 0x0000FFFFu : 0xF4u;
        ctx.r[2] = 0x0000FFFFu;
        ctx.r[3] = pending == 0xFFFFu ? 0x08000000u : actor;
    } else {
        ctx.r[1] = flags;
        ctx.r[2] = actor;
        ctx.r[3] = 0x08000000u;
    }
    std::fprintf(stderr,
        "kofxi C override entered: 0x%08x uni_action_candidate_consume_pending_f4\n",
        kActionCandidatePendingF4);
}

using ActionInputLift = decltype(&uni_action_candidate_input_08000100);

void call_action_candidate_input_common(dream::sh4::Ctx& ctx, dream::Memory& memory,
    ActionInputLift lift, std::uint32_t address, const char* name,
    bool copy_callback_registers = false) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    const std::uint32_t entry_sp = ctx.r[15];
    const std::uint32_t entry_pr = ctx.pr;
    const std::uint32_t entry_actor = ctx.r[4];
    if (address == kActionCandidateInputStateFlags) {
        if (const char* path = std::getenv("KOFXI_ACTION_CANDIDATE_CALL_TRACE");
            path && *path) {
            static std::FILE* trace = nullptr;
            if (!trace) {
                trace = std::fopen(path, "a");
                if (!trace)
                    throw std::runtime_error("cannot open action-candidate call trace");
            }
            std::fprintf(trace,
                "{\"target\":%u,\"return_pc\":%u,\"call_pc\":%u,"
                "\"actor\":%u,\"sp\":%u,\"cycles\":%llu,"
                "\"r0\":%u,\"r1\":%u,\"r2\":%u,\"r3\":%u}\n",
                address, entry_pr, entry_pr >= 4u ? entry_pr - 4u : 0u,
                ctx.r[4], entry_sp,
                static_cast<unsigned long long>(ctx.cycles),
                ctx.r[0], ctx.r[1], ctx.r[2], ctx.r[3]);
            std::fflush(trace);
        }
    }
    hal_mem_set_ram(dc.ram());
    ActionCandidateContext callback{ctx, &memory};
    callback.timed_leaf_address = address;
    const auto entry_flags_49c = dc.read32(entry_actor + 0x49Cu);
    const UniActionCandidateCalls calls{invoke_action_candidate, &callback,
        invoke_action_candidate_nested, invoke_action_candidate_action};
    ctx.r[0] = static_cast<std::uint32_t>(lift(entry_actor, entry_sp, &calls));
    const std::uint32_t actor = entry_actor;
    std::uint32_t resolved_state_flags = 0u;
    if (address == kActionCandidateInputStateFlags)
        resolved_state_flags = dc.read8(callback.last_resolved_state + 0x16u);
    // 077AF4 includes 077B92 and the inlined input-bit helper 083904.
    // Their rejected paths are shorter than the previously captured 78-cycle
    // accepted path. Keep both resolver results distinct, as in the C lift.
    const auto gate_flags = callback.last_state_flags & 3u;
    const bool action_4e = dc.read16(actor + 0xECu) == 0x4Eu;
    const std::uint32_t state94_gate_cost = action_4e ? 21u :
        (gate_flags == 3u ? 34u : ((gate_flags & 1u) ? 35u : 29u));
    const auto first_flags = callback.first_state_flags & 3u;
    const std::uint32_t state94_outer_cost = !action_4e && gate_flags != 3u
        ? 22u : (first_flags == 3u ? 39u :
            (ctx.r[0] == 0x94u ? 57u : 51u) + ((first_flags & 1u) ? 6u : 0u));
    const std::uint32_t cycle_gap = address == kActionCandidateInput078768 ?
        (callback.last_callback_target == 0x8C07880Cu ? 14u :
         (callback.last_callback_target == 0x8C0A4B16u ? 22u :
          ((dc.read32(actor + 0x48Cu) & 8u) != 0u ? 37u : 38u) +
            (ctx.r[0] == 0xFFFFFFFFu ? 1u : 0u))) :
        (address == kActionCandidateState94 ? state94_gate_cost + state94_outer_cost :
        (address == kActionCandidateInputStateFlags ?
            (dc.read16(actor + 0xECu) == 0x4Eu ? 21u :
             ((resolved_state_flags & 3u) == 3u ? 34u :
              ((resolved_state_flags & 1u) != 0u ? 35u : 29u))) :
        ((entry_flags_49c & 0x08000100u) != 0u ? 14u :
        (address == 0x8C077D12u ?
            (callback.last_callback_target == 0u ? 20u :
                (ctx.r[0] == 0xFFFFFFFFu ? 30u : 31u)) :
            (ctx.r[0] == 0xFFFFFFFFu ? 24u :
                (address == kActionCandidateInput842 ? 33u : 25u))))));
    ctx.cycles = callback.callback_ctx.cycles + cycle_gap - callback.charged_prefix_cycles;
    const bool generic_input_callback = address != kActionCandidateInput078768 &&
        address != kActionCandidateState94 && address != kActionCandidateInputStateFlags &&
        callback.last_callback_target != 0u;
    if (copy_callback_registers || address == kActionCandidateInputStateFlags ||
        generic_input_callback) {
        for (unsigned reg = 1u; reg != 15u; ++reg)
            ctx.r[reg] = callback.callback_ctx.r[reg];
    }
    if (generic_input_callback) {
        ctx.r[3] = 0xFFFFu;
        ctx.t = ctx.r[0] == 0xFFFFFFFFu;
        if (address == kActionCandidateInput842 && ctx.r[0] != 0xFFFFFFFFu) {
            ctx.r[2] = 0u;
            ctx.r[3] = actor;
        }
    }
    if (address == kActionCandidateInputStateFlags) {
        const std::uint32_t result_state = callback.last_resolved_state;
        if (dc.read16(actor + 0xECu) == 0x4Eu) {
            ctx.r[1] = 0xECu;
        } else {
            ctx.r[1] = 0x16u;
            if ((dc.read8(result_state + 0x16u) & 1u) != 0u)
                ctx.r[2] = 0x16u;
        }
    }
    // The C lift replaces the wrapper's frame, so close the wrapper frame in
    // the guest context just as its original epilogue does.
    ctx.r[15] = entry_sp;
    ctx.pr = entry_pr;
    std::fprintf(stderr, "kofxi C override entered: 0x%08x %s\n", address, name);
}

void call_action_candidate_input(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_08000100, kActionCandidateInput,
        "uni_action_candidate_input_08000100");
}

void call_action_candidate_input_d10(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080d10, kActionCandidateInputD10,
        "uni_action_candidate_input_080d10");
}

void call_action_candidate_input_a6c(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080a6c, kActionCandidateInputA6C,
        "uni_action_candidate_input_080a6c");
}

void call_action_candidate_input_cd0(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080cd0, kActionCandidateInputCD0,
        "uni_action_candidate_input_080cd0");
}

void call_action_candidate_input_842(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080842, kActionCandidateInput842,
        "uni_action_candidate_input_080842");
}

void call_action_candidate_input_dd0(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080dd0, kActionCandidateInputDD0,
        "uni_action_candidate_input_080dd0");
}

void call_action_candidate_input_state_flags(dream::sh4::Ctx& ctx,
    dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_state_flags, kActionCandidateInputStateFlags,
        "uni_action_candidate_input_state_flags");
}

void call_action_candidate_input_0034(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_080034, kActionCandidateInput0034,
        "uni_action_candidate_input_080034");
}

void call_action_candidate_input_ffd8(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_07ffd8, kActionCandidateInputFFD8,
        "uni_action_candidate_input_07ffd8");
}

void call_action_candidate_state94(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    const std::uint32_t actor = ctx.r[4];
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_state_94, kActionCandidateState94,
        "uni_action_candidate_input_state_94");
    if (ctx.r[0] == 0x94u) {
        ctx.r[1] = 0x16u;
        ctx.r[2] = actor;
        ctx.r[3] = 6u;
        ctx.r[4] = actor + 0x268u;
    }
}

void call_action_candidate_input_078768(dream::sh4::Ctx& ctx,
    dream::Memory& memory) {
    call_action_candidate_input_common(ctx, memory,
        uni_action_candidate_input_078768, kActionCandidateInput078768,
        "uni_action_candidate_input_078768", true);
}

// Bridge for the 0x8C055784 adapter (opt-in until its Ctx differential passes). The
// recovered stages do the RAM work; the two original callees run as real guest calls so
// their register, cycle and IRQ effects stay part of the contract. The payload copy is
// issued exactly once, at the original call site: two copies over overlapping buffers are
// not idempotent.
struct RequestTransferBridge {
    dream::sh4::Ctx* live = nullptr;
    dream::Memory* memory = nullptr;
    unsigned calls = 0u;
    const char* tag = "request_transfer";

    std::uint32_t begin(std::uint32_t entry, std::uint32_t* destination, std::uint32_t* system,
                        std::uint32_t* pending) {
        return uni_8c055784_begin(entry, destination, system, pending);
    }
    void finish(std::uint32_t entry, std::uint32_t* system, std::uint32_t* count) {
        (void)uni_8c055784_finish(entry, system, count);
    }
    void memmove(std::uint32_t destination, std::uint32_t source, std::uint32_t length) {
        call(0x8C0FC7E0u, 0x8C0557C4u, destination, source, length, true);
    }
    void report(std::uint32_t status) {
        // The original loads only r4 and r5 at this site: r6/r7 keep their live values.
        call(0x8C0336A8u, 0x8C0557DEu, 0x8C055784u, status, 0u, false);
    }
    // Runs on the live context, like a real `jsr`: the callee's r0..r15, SR, T, cycles and
    // next_event all land where the original's call would put them, including any IRQ it
    // services. The call-site PC is left alone; call_guest_indirect dispatches by target.
    void call(std::uint32_t target, std::uint32_t return_pc, std::uint32_t r4, std::uint32_t r5,
              std::uint32_t r6, bool load_r6) {
        kofxi_uni_probe_note_callee(target, tag);
        live->pr = return_pc;
        live->r[4] = r4;
        live->r[5] = r5;
        if (load_r6)
            live->r[6] = r6;
        ++calls;
        dream::sh4::call_guest_indirect(*live, *memory, target);
    }
};

void call_request_transfer_override(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    RequestTransferBridge bridge;
    bridge.live = &ctx;
    bridge.memory = &memory;
    kofxi::call_request_transfer(ctx, memory, bridge);
    kofxi_uni_probe_note_entry(0x8C055784u, "uni_request_transfer");
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c055784 uni_request_transfer\n");
        reported = true;
    }
}

// The request tramo (consumer, transfer, send, confirm) is validated on two layers - the
// directed Ctx differentials and a 7400-frame replay with all four active, indistinguishable
// from the translated baseline - so it is part of KOFXI_C_FUNCS=all. The translated baseline
// stays the same binary with no KOFXI_C_FUNCS at all. Anything not validated that way must stay
// in this list and be requested by name.
bool excluded_from_all(const std::string& name) {
    // Nothing is excluded today: every manual override in this file is validated on both layers.
    // Keep the hook so a new adapter can be held back from `all` until its differential passes.
    (void)name;
    return false;
}

// Bridge for the 0x8C0556F0 adapter (opt-in until its Ctx differential passes). The adapter
// owns the SR critical section, the clearing loop and the per-iteration polls; the only
// guest call is the notification to 0x8C058D0C.
struct RequestConfirmBridge {
    dream::sh4::Ctx* live = nullptr;
    dream::Memory* memory = nullptr;
    unsigned calls = 0u;
    const char* tag = "request_confirm";

    void notify(std::uint32_t r4, std::uint32_t r5, std::uint32_t return_pc) {
        kofxi_uni_probe_note_callee(0x8C058D0Cu, tag);
        live->pr = return_pc;
        live->r[4] = r4;
        live->r[5] = r5;
        ++calls;
        dream::sh4::call_guest_indirect(*live, *memory, 0x8C058D0Cu);
    }
};

void call_request_confirm_override(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    RequestConfirmBridge bridge;
    bridge.live = &ctx;
    bridge.memory = &memory;
    kofxi::call_request_confirm(ctx, memory, bridge);
    kofxi_uni_probe_note_entry(0x8C0556F0u, "uni_request_confirm");
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c0556f0 uni_request_confirm\n");
        reported = true;
    }
}

// Bridge for the 0x8C05567C adapter (opt-in until the game-level comparison runs). The adapter
// mirrors the original block by block - registers, cycles, the pushed fifth argument and the
// four interleaved reads of the system pointer - so this bridge only dispatches the three
// guest calls, with the arguments the adapter already placed, like a real `jsr`.
struct RequestSendBridge {
    dream::sh4::Ctx* live = nullptr;
    dream::Memory* memory = nullptr;
    unsigned calls = 0u, transfers = 0u;
    const char* tag = "request_send";

    void dispatch(std::uint32_t target) {
        ++calls;
        kofxi_uni_probe_note_callee(target, tag);
        dream::sh4::call_guest_indirect(*live, *memory, target);
    }
    void transfer() { ++transfers; dispatch(0x8C01BB58u); }
    void second() { dispatch(0x8C0320DCu); }
    void report() { dispatch(0x8C0336A8u); }
};


// Bridge for the 0x8C04B3D4 adapter (opt-in until the game-level comparison runs). The adapter
// mirrors the original block by block - frame, SR critical section, the queue loop with its
// interrupt poll and every call-site charge - so this bridge only dispatches the four guest
// calls. When the transfer and send overrides are active as well, those dispatches enter the
// adapted functions, which is the tramo composing through the same mechanism.
struct RequestConsumerBridge {
    dream::sh4::Ctx* live = nullptr;
    dream::Memory* memory = nullptr;
    unsigned calls = 0u, states = 0u, transfers = 0u, sends = 0u, reports = 0u;
    const char* tag = "request_consumer";

    void dispatch(std::uint32_t target) {
        ++calls;
        kofxi_uni_probe_note_callee(target, tag);
        dream::sh4::call_guest_indirect(*live, *memory, target);
    }
    void state() { ++states; dispatch(0x8C04BE14u); }
    void transfer() { ++transfers; dispatch(0x8C055784u); }
    void send() { ++sends; dispatch(0x8C05567Cu); }
    void report() { ++reports; dispatch(0x8C0336A8u); }
};

void call_request_consumer_override(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    RequestConsumerBridge bridge;
    bridge.live = &ctx;
    bridge.memory = &memory;
    kofxi::call_request_consumer(ctx, memory, bridge);
    kofxi_uni_probe_note_entry(0x8C04B3D4u, "uni_request_consumer");
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c04b3d4 uni_request_consumer\n");
        reported = true;
    }
}

void call_request_send_override(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    RequestSendBridge bridge;
    bridge.live = &ctx;
    bridge.memory = &memory;
    kofxi::call_request_send(ctx, memory, bridge);
    kofxi_uni_probe_note_entry(0x8C05567Cu, "uni_request_send");
    static bool reported = false;
    if (!reported) {
        std::fprintf(stderr, "kofxi C override entered: 0x8c05567c uni_request_send\n");
        reported = true;
    }
}

bool selected(const char* list, const char* name) {
    if (!list || !*list)
        return false;
    const std::string needle(name);
    const std::string hex = "0x8c07ff10";
    const std::string hex_upper = "0x8C07FF10";
    const std::string pair_hex = "0x8c0b4c86";
    const std::string pair_hex_upper = "0x8C0B4C86";
    const std::string scaled_hex = "0x8c0a500c";
    const std::string scaled_hex_upper = "0x8C0A500C";
    const std::string receiver_scale_hex = "0x8c0a522c";
    const std::string receiver_scale_hex_upper = "0x8C0A522C";
    const std::string bucket_scale_hex = "0x8c0a52ca";
    const std::string bucket_scale_hex_upper = "0x8C0A52CA";
    const std::string damage_effect_hex = "0x8c0a5378";
    const std::string damage_effect_hex_upper = "0x8C0A5378";
    const std::string action_selector_hex = "0x8c0a4410";
    const std::string action_selector_hex_upper = "0x8C0A4410";
    const std::string action_candidate_hex = "0x8c07794c";
    const std::string action_candidate_hex_upper = "0x8C07794C";
    const std::string action_candidate_f4_hex = "0x8c07799c";
    const std::string action_candidate_f4_hex_upper = "0x8C07799C";
    const std::string action_candidate_input_hex = "0x8c077a44";
    const std::string action_candidate_input_hex_upper = "0x8C077A44";
    const std::string action_candidate_d10_hex = "0x8c077a9c";
    const std::string action_candidate_d10_hex_upper = "0x8C077A9C";
    const std::string action_candidate_a6c_hex = "0x8c0779ec";
    const std::string action_candidate_a6c_hex_upper = "0x8C0779EC";
    const std::string action_candidate_cd0_hex = "0x8c077bfc";
    const std::string action_candidate_cd0_hex_upper = "0x8C077BFC";
    const std::string action_candidate_842_hex = "0x8c077c4e";
    const std::string action_candidate_842_hex_upper = "0x8C077C4E";
    const std::string action_candidate_dd0_hex = "0x8c077d82";
    const std::string action_candidate_dd0_hex_upper = "0x8C077D82";
    const std::string action_candidate_state_flags_hex = "0x8c077b92";
    const std::string action_candidate_state_flags_hex_upper = "0x8C077B92";
    const std::string action_candidate_0034_hex = "0x8c077d12";
    const std::string action_candidate_0034_hex_upper = "0x8C077D12";
    const std::string action_candidate_ffd8_hex = "0x8c077cb6";
    const std::string action_candidate_ffd8_hex_upper = "0x8C077CB6";
    const std::string action_candidate_state94_hex = "0x8c077af4";
    const std::string action_candidate_state94_hex_upper = "0x8C077AF4";
    const std::string action_candidate_078768_hex = "0x8c078768";
    const std::string action_candidate_078768_hex_upper = "0x8C078768";
    for (const char* p = list; *p;) {
        const char* end = std::strchr(p, ',');
        const std::string token(p, end ? static_cast<std::size_t>(end - p) : std::strlen(p));
        if ((token == "all" && !excluded_from_all(needle)) ||
            token == needle || token == hex || token == hex_upper ||
            (needle == "uni_record_contact_pair" &&
             (token == pair_hex || token == pair_hex_upper)) ||
            (needle == "uni_combat_scaled_parameter" &&
             (token == scaled_hex || token == scaled_hex_upper)) ||
            (needle == "uni_combat_receiver_scale" &&
             (token == receiver_scale_hex || token == receiver_scale_hex_upper)) ||
            (needle == "uni_combat_damage_bucket_scale" &&
             (token == bucket_scale_hex || token == bucket_scale_hex_upper)) ||
            (needle == "uni_combat_compute_damage_effect" &&
             (token == damage_effect_hex || token == damage_effect_hex_upper)) ||
            (needle == "uni_action_candidate_consume_pending_f2" &&
             (token == action_candidate_hex || token == action_candidate_hex_upper)) ||
            (needle == "uni_action_candidate_consume_pending_f4" &&
             (token == action_candidate_f4_hex || token == action_candidate_f4_hex_upper)) ||
            (needle == "uni_action_candidate_input_08000100" &&
             (token == action_candidate_input_hex || token == action_candidate_input_hex_upper)) ||
            (needle == "uni_action_candidate_input_080d10" &&
             (token == action_candidate_d10_hex || token == action_candidate_d10_hex_upper)) ||
            (needle == "uni_action_candidate_input_080a6c" &&
             (token == action_candidate_a6c_hex || token == action_candidate_a6c_hex_upper)) ||
            (needle == "uni_action_candidate_input_080cd0" &&
             (token == action_candidate_cd0_hex || token == action_candidate_cd0_hex_upper)) ||
            (needle == "uni_action_candidate_input_080842" &&
             (token == action_candidate_842_hex || token == action_candidate_842_hex_upper)) ||
            (needle == "uni_action_candidate_input_080dd0" &&
             (token == action_candidate_dd0_hex || token == action_candidate_dd0_hex_upper)) ||
            (needle == "uni_action_candidate_input_state_flags" &&
             (token == action_candidate_state_flags_hex ||
              token == action_candidate_state_flags_hex_upper)) ||
            (needle == "uni_action_candidate_input_080034" &&
             (token == action_candidate_0034_hex || token == action_candidate_0034_hex_upper)) ||
            (needle == "uni_action_candidate_input_07ffd8" &&
             (token == action_candidate_ffd8_hex || token == action_candidate_ffd8_hex_upper)) ||
            (needle == "uni_action_candidate_input_state_94" &&
             (token == action_candidate_state94_hex ||
              token == action_candidate_state94_hex_upper)) ||
            (needle == "uni_action_candidate_input_078768" &&
             (token == action_candidate_078768_hex ||
              token == action_candidate_078768_hex_upper)) ||
            (needle == "uni_select_input_action" &&
             (token == action_selector_hex || token == action_selector_hex_upper)))
            return true;
        if (end)
            p = end + 1;
        else
            break;
    }
    return false;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Bodies transcribed by scripts/uni_transcode.py (see docs/decomp/kofxi/transcode.md).
//
// A transcribed body works on UniSec4Regs and expects every guest call it makes to run on the
// caller's own register file and stack, which is exactly what the live Ctx is: the dispatch is a
// call_guest_indirect on it, with the file copied in and the results copied back, and the callee's
// cycles land in the live counter. The body reports the cycle charges the generated unit makes
// explicit and the destination of its `rts`, so an original that returned somewhere other than its
// caller raises the same non-local return the generated unit would have raised.
// ---------------------------------------------------------------------------------------------
struct TranscribedBridge {
    dream::sh4::Ctx* live = nullptr;
    dream::Memory* memory = nullptr;
    unsigned calls = 0u;

    static std::uint32_t dispatch(void* context, std::uint32_t target) {
        auto& b = *static_cast<TranscribedBridge*>(context);
        ++b.calls;
        // No per-call probe note here: a transcribed body makes a guest call every few instructions,
        // so one event per call buries the probe log (hundreds of megabytes in a single run). The
        // entry note is once per body and the tramo adapters keep their own.
        dream::sh4::call_guest_indirect(*b.live, *b.memory, target);
        return b.live->r[0];
    }
    static std::uint32_t invoke(void* context, std::uint32_t target, unsigned, std::uint32_t r4,
                                std::uint32_t r5, std::uint32_t r6) {
        auto& b = *static_cast<TranscribedBridge*>(context);
        b.live->r[4] = r4;
        b.live->r[5] = r5;
        b.live->r[6] = r6;
        return dispatch(context, target);
    }
    static std::uint32_t invoke_many(void* context, std::uint32_t target, unsigned count,
                                     const std::uint32_t* arguments) {
        auto& b = *static_cast<TranscribedBridge*>(context);
        for (unsigned i = 0; i < 4u; ++i) b.live->r[4u + i] = arguments[i];
        if (count >= 5u) b.memory->write32(b.live->r[15], arguments[4]);
        return dispatch(context, target);
    }
    static void poll(void* context, uint32_t poll_pc, UniSec4Regs* regs) {
        auto& b = *static_cast<TranscribedBridge*>(context);
        b.live->pc = poll_pc;
        // Publish first so the check sees the guest time the body has reached, then deliver if due:
        // that is what the generated code does at every poll site.
        b.live->cycles += regs->cycles;
        regs->cycles = 0u;
        if (b.live->cycles < b.live->next_event)
            return;
        // The generated poll runs on the live context, so the live context has to hold the body's
        // registers before the handler saves them, and the body has to see whatever the handler
        // changed after it - the same round trip invoke_regs() does around a call. Skipping it
        // interrupts a stale register/stack snapshot.
        for (unsigned i = 0; i != 16u; ++i) b.live->r[i] = regs->r[i];
        b.live->t = regs->t;
        b.live->macl = regs->macl;
        b.live->mach = regs->mach;
        b.live->pr = regs->pr;
        dream::sh4::deliver_irq(*b.live, *b.memory);
        for (unsigned i = 0; i != 16u; ++i) regs->r[i] = b.live->r[i];
        regs->t = b.live->t;
        regs->macl = b.live->macl;
        regs->mach = b.live->mach;
    }
    static std::uint32_t invoke_regs(void* context, std::uint32_t target, UniSec4Regs* regs) {
        auto& b = *static_cast<TranscribedBridge*>(context);
        // Publish the cycles the body has accumulated so far into the live counter before the call:
        // a translated caller would have charged them already, so the callee and any interrupt poll
        // inside it must see the same guest time. The counter is then zeroed so the remaining delta
        // is what call_transcribed() adds at return, without charging anything twice.
        b.live->cycles += regs->cycles;
        regs->cycles = 0u;
        for (unsigned i = 0; i != 16u; ++i) b.live->r[i] = regs->r[i];
        b.live->t = regs->t;
        b.live->macl = regs->macl;
        b.live->mach = regs->mach;
        b.live->pr = regs->pr;
        const std::uint32_t result = dispatch(context, target);
        for (unsigned i = 0; i != 16u; ++i) regs->r[i] = b.live->r[i];
        regs->t = b.live->t;
        regs->macl = b.live->macl;
        regs->mach = b.live->mach;
        return result;
    }
};

template <std::uint32_t (*Body)(UniSec4Regs*, const UniSec4Calls*)>
void call_transcribed(std::uint32_t address, const char* name, dream::sh4::Ctx& ctx,
                      dream::Memory& memory) {
    hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
    // The generated body polls at entry and the transcription drops that line, so the override does
    // it here: otherwise a due interrupt is delivered by the translated run and not by this one,
    // which shifts the guest clock and the event schedule. The poll PC is the function's entry,
    // exactly as the generated prologue sets it (`c.pc = <entry>; deliver_irq(c, m);`); without it
    // an interrupt taken here would save and resume at a stale caller or callee PC.
    // A mid-body poll callback must do the same with its own site PC (see UniSec4Poll).
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = address;
        dream::sh4::deliver_irq(ctx, memory);
    }
    TranscribedBridge bridge;
    bridge.live = &ctx;
    bridge.memory = &memory;
    UniSec4Calls calls{};
    calls.context = &bridge;
    calls.invoke = &TranscribedBridge::invoke;
    calls.invoke_many = &TranscribedBridge::invoke_many;
    calls.invoke_regs = &TranscribedBridge::invoke_regs;
    calls.poll = &TranscribedBridge::poll;
    UniSec4Regs regs{};
    for (unsigned i = 0; i != 16u; ++i) regs.r[i] = ctx.r[i];
    regs.t = ctx.t;
    regs.macl = ctx.macl;
    regs.mach = ctx.mach;
    regs.pr = ctx.pr;
    // The entry PR has to be saved before the body runs: the body restores pr from its own frame and
    // reports its rts destination in regs.pc, so comparing against ctx.pr after the write-back would
    // compare the value with itself and never see an altered return target.
    const std::uint32_t entry_pr = ctx.pr;
    const std::uint32_t result = Body(&regs, &calls);
    for (unsigned i = 0; i != 16u; ++i) ctx.r[i] = regs.r[i];
    ctx.t = regs.t;
    ctx.macl = regs.macl;
    ctx.mach = regs.mach;
    ctx.pr = regs.pr;
    ctx.cycles += regs.cycles;
    ctx.r[0] = result;
    static bool reported = false;
    if (!reported) {
        kofxi_uni_probe_note_entry(address, name);
        std::fprintf(stderr, "kofxi C override entered: 0x%08x %s\n", address, name);
        reported = true;
    }
    if (regs.pc != entry_pr) {
        std::fprintf(stderr, "kofxi C override: 0x%08x returned to 0x%08x, not to its caller 0x%08x "
                             "(non-local return)\n", address, regs.pc, entry_pr);
        ctx.pc = regs.pc;
        throw dream::sh4::NonLocalReturn{regs.pc};
    }
}

struct TranscribedBody {
    std::uint32_t address;
    dream::sh4::GuestFn fn;
    const char* name;
    /* The default boot enables only bodies with game-level evidence: a body the probe never enters
     * in the validated scenarios stays opt-in by name, which is the rule every other override in
     * this file follows. */
    bool default_enabled;
};

// True when the KOFXI_C_FUNCS list carries `text` as one of its comma-separated tokens.
static bool named(const char* list, const char* text) {
    if (!list || !*list) return false;
    for (const char* cursor = list; *cursor;) {
        const char* end = std::strchr(cursor, ',');
        const std::size_t length = end ? static_cast<std::size_t>(end - cursor) : std::strlen(cursor);
        if (std::strlen(text) == length && std::strncmp(cursor, text, length) == 0) return true;
        if (!end) break;
        cursor = end + 1;
    }
    return false;
}

// The movement batch of F4: the state path 0x8C075A2C drives, transcribed from the generated units.
// Active in the default boot since the game-level comparison against the translated baseline passed
// on three scenarios (movement, contact and projectile: status=pass, gameplay_state_equivalent and
// timing_status=equivalent each time); it can also be named directly
// (`KOFXI_C_FUNCS=uni_transcribed_movement`) or by a single address.
// The combat input batch of F4: the selector and the 0x8C077xxx/0x8C080xxx candidate and decode
// family the input cells exercise. Same contract as the movement group; the three bodies whose
// branches need table bits no tested script sets were verified on synthetic entries and stay
// opt-in, which is the rule for anything without game-level evidence.
const TranscribedBody kTranscribedInput[] = {
    {0x8C07FFD8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07ffd8>(0x8C07FFD8u, "uni_8c07ffd8", c, m); }, "uni_8c07ffd8", true},
    {0x8C080034u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080034>(0x8C080034u, "uni_8c080034", c, m); }, "uni_8c080034", true},
    {0x8C080842u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080842>(0x8C080842u, "uni_8c080842", c, m); }, "uni_8c080842", true},
    {0x8C080A6Cu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080a6c>(0x8C080A6Cu, "uni_8c080a6c", c, m); }, "uni_8c080a6c", true},
    {0x8C080CD0u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080cd0>(0x8C080CD0u, "uni_8c080cd0", c, m); }, "uni_8c080cd0", true},
    {0x8C080D10u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080d10>(0x8C080D10u, "uni_8c080d10", c, m); }, "uni_8c080d10", true},
    {0x8C080D84u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080d84>(0x8C080D84u, "uni_8c080d84", c, m); }, "uni_8c080d84", true},
    {0x8C080DD0u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080dd0>(0x8C080DD0u, "uni_8c080dd0", c, m); }, "uni_8c080dd0", true},
    {0x8C0A36EAu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0a36ea>(0x8C0A36EAu, "uni_8c0a36ea", c, m); }, "uni_8c0a36ea", true},
    {0x8C07914Eu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07914e>(0x8C07914Eu, "uni_8c07914e", c, m); }, "uni_8c07914e", false},
    {0x8C07A210u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07a210>(0x8C07A210u, "uni_8c07a210", c, m); }, "uni_8c07a210", true},
    {0x8C07A3E2u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07a3e2>(0x8C07A3E2u, "uni_8c07a3e2", c, m); }, "uni_8c07a3e2", true},
    {0x8C07A920u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07a920>(0x8C07A920u, "uni_8c07a920", c, m); }, "uni_8c07a920", true},
    {0x8C07DD9Cu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07dd9c>(0x8C07DD9Cu, "uni_8c07dd9c", c, m); }, "uni_8c07dd9c", true},
    {0x8C07F724u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07f724>(0x8C07F724u, "uni_8c07f724", c, m); }, "uni_8c07f724", true},
    {0x8C080120u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080120>(0x8C080120u, "uni_8c080120", c, m); }, "uni_8c080120", true},
    {0x8C08026Cu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c08026c>(0x8C08026Cu, "uni_8c08026c", c, m); }, "uni_8c08026c", true},
    {0x8C0803D8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0803d8>(0x8C0803D8u, "uni_8c0803d8", c, m); }, "uni_8c0803d8", true},
    {0x8C080488u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080488>(0x8C080488u, "uni_8c080488", c, m); }, "uni_8c080488", true},
    {0x8C080534u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080534>(0x8C080534u, "uni_8c080534", c, m); }, "uni_8c080534", true},
    {0x8C0805E0u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0805e0>(0x8C0805E0u, "uni_8c0805e0", c, m); }, "uni_8c0805e0", true},
    {0x8C080688u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080688>(0x8C080688u, "uni_8c080688", c, m); }, "uni_8c080688", false},
    {0x8C080764u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080764>(0x8C080764u, "uni_8c080764", c, m); }, "uni_8c080764", true},
    {0x8C080828u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c080828>(0x8C080828u, "uni_8c080828", c, m); }, "uni_8c080828", false},
    {0x8C0A3668u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0a3668>(0x8C0A3668u, "uni_8c0a3668", c, m); }, "uni_8c0a3668", true},
    {0x8C0A3CACu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0a3cac>(0x8C0A3CACu, "uni_8c0a3cac", c, m); }, "uni_8c0a3cac", true},
};

const TranscribedBody kTranscribedMovement[] = {
    {0x8C06E3A8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c06e3a8>(0x8C06E3A8u, "uni_8c06e3a8", c, m); }, "uni_8c06e3a8", true},
    {0x8C076870u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c076870>(0x8C076870u, "uni_8c076870", c, m); }, "uni_8c076870", true},
    {0x8C0DC6B4u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0dc6b4>(0x8C0DC6B4u, "uni_8c0dc6b4", c, m); }, "uni_8c0dc6b4", true},
    {0x8C076EACu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c076eac>(0x8C076EACu, "uni_8c076eac", c, m); }, "uni_8c076eac", true},
    {0x8C076EDEu, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c076ede>(0x8C076EDEu, "uni_8c076ede", c, m); }, "uni_8c076ede", true},
    {0x8C0773F8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0773f8>(0x8C0773F8u, "uni_8c0773f8", c, m); }, "uni_8c0773f8", true},
    {0x8C07CBD8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c07cbd8>(0x8C07CBD8u, "uni_8c07cbd8", c, m); }, "uni_8c07cbd8", true},
    {0x8C09EB60u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c09eb60>(0x8C09EB60u, "uni_8c09eb60", c, m); }, "uni_8c09eb60", true},
    {0x8C0A4A78u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0a4a78>(0x8C0A4A78u, "uni_8c0a4a78", c, m); }, "uni_8c0a4a78", true},
    {0x8C0CF610u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0cf610>(0x8C0CF610u, "uni_8c0cf610", c, m); }, "uni_8c0cf610", true},
    {0x8C0DCAA8u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0dcaa8>(0x8C0DCAA8u, "uni_8c0dcaa8", c, m); }, "uni_8c0dcaa8", false},
    {0x8C0DCB04u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0dcb04>(0x8C0DCB04u, "uni_8c0dcb04", c, m); }, "uni_8c0dcb04", false},
    {0x8C0BCA26u, [](dream::sh4::Ctx& c, dream::Memory& m) { call_transcribed<uni_8c0bca26>(0x8C0BCA26u, "uni_8c0bca26", c, m); }, "uni_8c0bca26", true},
};

void kofxi_configure_manual_functions() {
    const char* requested = std::getenv("KOFXI_C_FUNCS");
    // Two explicit configurations around the validated request tramo:
    //   KOFXI_C_FUNCS unset   default boot: the tramo is adapted, everything else translated
    //   KOFXI_C_FUNCS=none    pure translated baseline on this same binary, for comparisons
    // Any other value keeps the previous opt-in-by-name behaviour.
    const bool translated_baseline = requested && (std::strcmp(requested, "none") == 0 ||
                                                   std::strcmp(requested, "0") == 0);
    const bool default_boot = !translated_baseline && (!requested || !*requested);
    if (translated_baseline)
        requested = "none";
    std::vector<std::pair<std::uint32_t, dream::sh4::GuestFn>> overrides;
    // Entry-only context composition, explicit opt-in only; original internal
    // resume dispatch is retained. Not selected by default or `all`.
    if(named(requested,"uni_a029_context_regs") || named(requested,"0x8c0991be")) {
        overrides.push_back({0x8c0991beu,kofxi::call_a029_context});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_context_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0991be uni_a029_context_regs (explicit opt-in)\n");
    }
    // Transitive queue -> dispatcher composition as an explicit runtime opt-in: the
    // 08258C override composes its own 0A2060 call site to the C dispatcher body,
    // while every nested dispatcher callee stays an original guest call. Never
    // default boot or `all`; the emitted route and the original internal resume
    // remain and no bridge is retired.
    if (named(requested,"uni_a029_event_dispatch") || named(requested,"0x8c08258c")) {
        overrides.push_back({0x8c08258cu,[](dream::sh4::Ctx& c,dream::Memory& m) {
            kofxi::call_a029_register_body<uni_a029_08258c_regs,kofxi::a029_context_original_guest,true>(c,m);
        }});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_event_dispatch_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c08258c uni_a029_event_dispatch (queue+dispatcher, explicit opt-in)\n");
    }
    // Directed CPU/memory/IRQ contract verified; explicit opt-in only, never
    // default boot or `all`. The manual A029 body retains its bridge meanwhile.
    if (named(requested,"uni_a029_079230_regs") || named(requested,"0x8c079230")) {
        overrides.push_back({0x8c079230u,call_a029_leaf_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_leaf_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c079230 uni_a029_079230_regs (explicit opt-in)\n");
    }
    // Resource handler 0x8C0C3B34 and dispatcher 0x8C0C6338 register-body overrides.
    // The emitted dispatcher's low-selector call site (0x8c0c647e) goes through
    // call_guest_indirect, so the handler override also composes with the emitted
    // dispatcher; the dispatcher override composes with it through the same
    // callback. Never default boot or `all`.
    if (named(requested,"uni_a029_0c3b34_regs") || named(requested,"0x8c0c3b34")) {
        overrides.push_back({0x8c0c3b34u,call_a029_handler_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_handler_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c3b34 uni_a029_0c3b34_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c6338_regs") || named(requested,"0x8c0c6338")) {
        overrides.push_back({0x8c0c6338u,call_a029_dispatch_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_dispatch_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c6338 uni_a029_0c6338_regs (explicit opt-in)\n");
    }
    // 0x8C0C6200 register body: verified synthetic + natural entry, but still
    // explicit opt-in. Never default boot or `all` until a full replay and
    // runtime acceptance exist.
    if (named(requested,"uni_a029_0c6200_regs") || named(requested,"0x8c0c6200")) {
        overrides.push_back({0x8c0c6200u,call_a029_6200_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_6200_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c6200 uni_a029_0c6200_regs (explicit opt-in)\n");
    }
    // 0A2060 direct override: the verified entry-only body, registered only by
    // name. The 08258C composition remains a separate opt-in; when this override
    // is active, set_function_overrides takes precedence at the composed site.
    if (named(requested,"uni_a029_0c62d6_regs") || named(requested,"0x8c0c62d6")) {
        overrides.push_back({0x8c0c62d6u,call_a029_62d6_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_62d6_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c62d6 uni_a029_0c62d6_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0939b0_regs") || named(requested,"0x8c0939b0")) {
        overrides.push_back({0x8c0939b0u,call_a029_939b0_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_939b0_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0939b0 uni_a029_0939b0_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0bf808_regs") || named(requested,"0x8c0bf808")) {
        overrides.push_back({0x8c0bf808u,call_a029_bf808_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_bf808_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0bf808 uni_a029_0bf808_regs (explicit opt-in)\n");
    }
    // Register-exact callees that previously had only a semantic RAM body.
    // Each name is explicit opt-in; the handler overrides above compose with
    // them through call_guest_indirect at every emitted call site.
    static bool compose_reported=false;
    auto select_compose=[&](const char* name,const char* hex,std::uint32_t address,
                            dream::sh4::GuestFn fn) {
        if(named(requested,name) || named(requested,hex)) {
            overrides.push_back({address,fn});
            if(!compose_reported){std::atexit(report_a029_callees_compose_entries);compose_reported=true;}
            std::fprintf(stderr,"kofxi C override selected: 0x%08x %s (explicit opt-in)\n",address,name);
        }
    };
    select_compose("uni_a029_0bf2b8_regs","0x8c0bf2b8",0x8c0bf2b8u,call_a029_bf2b8_logged);
    select_compose("uni_a029_0825e4_regs","0x8c0825e4",0x8c0825e4u,call_a029_0825e4_logged);
    select_compose("uni_a029_0bca62_regs","0x8c0bca62",0x8c0bca62u,call_a029_0bca62_logged);
    select_compose("uni_a029_0b1788_regs","0x8c0b1788",0x8c0b1788u,call_a029_0b1788_logged);
    select_compose("uni_a029_0b16d4_regs","0x8c0b16d4",0x8c0b16d4u,call_a029_0b16d4_logged);
    select_compose("uni_a029_08d170_regs","0x8c08d170",0x8c08d170u,call_a029_08d170_logged);
    if (named(requested,"uni_a029_0c4ace_regs") || named(requested,"0x8c0c4ace")) {
        overrides.push_back({0x8c0c4aceu,call_a029_4ace_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_ec94_pair_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c4ace uni_a029_0c4ace_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c4c32_regs") || named(requested,"0x8c0c4c32")) {
        overrides.push_back({0x8c0c4c32u,call_a029_4c32_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_ec94_pair_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c4c32 uni_a029_0c4c32_regs (explicit opt-in)\n");
    }
    static bool ec94_remaining_reported=false;
    if (named(requested,"uni_a029_0c5588_regs") || named(requested,"0x8c0c5588")) {
        overrides.push_back({0x8c0c5588u,call_a029_5588_logged});
        if(!ec94_remaining_reported){std::atexit(report_a029_ec94_remaining_entries);ec94_remaining_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c5588 uni_a029_0c5588_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c56f4_regs") || named(requested,"0x8c0c56f4")) {
        overrides.push_back({0x8c0c56f4u,call_a029_56f4_logged});
        if(!ec94_remaining_reported){std::atexit(report_a029_ec94_remaining_entries);ec94_remaining_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c56f4 uni_a029_0c56f4_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c5854_regs") || named(requested,"0x8c0c5854")) {
        overrides.push_back({0x8c0c5854u,call_a029_5854_logged});
        if(!ec94_remaining_reported){std::atexit(report_a029_ec94_remaining_entries);ec94_remaining_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c5854 uni_a029_0c5854_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c5b42_regs") || named(requested,"0x8c0c5b42")) {
        overrides.push_back({0x8c0c5b42u,call_a029_5b42_logged});
        if(!ec94_remaining_reported){std::atexit(report_a029_ec94_remaining_entries);ec94_remaining_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c5b42 uni_a029_0c5b42_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c5c38_regs") || named(requested,"0x8c0c5c38")) {
        overrides.push_back({0x8c0c5c38u,call_a029_5c38_logged});
        if(!ec94_remaining_reported){std::atexit(report_a029_ec94_remaining_entries);ec94_remaining_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c5c38 uni_a029_0c5c38_regs (explicit opt-in)\n");
    }
    static bool ec94_bcde_reported=false;
    if (named(requested,"uni_a029_0c5238_regs") || named(requested,"0x8c0c5238")) {
        overrides.push_back({0x8c0c5238u,call_a029_5238_logged});
        if(!ec94_bcde_reported){std::atexit(report_a029_ec94_bcde_entries);ec94_bcde_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c5238 uni_a029_0c5238_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c53e0_regs") || named(requested,"0x8c0c53e0")) {
        overrides.push_back({0x8c0c53e0u,call_a029_53e0_logged});
        if(!ec94_bcde_reported){std::atexit(report_a029_ec94_bcde_entries);ec94_bcde_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c53e0 uni_a029_0c53e0_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c4f9c_regs") || named(requested,"0x8c0c4f9c")) {
        overrides.push_back({0x8c0c4f9cu,call_a029_4f9c_logged});
        if(!ec94_bcde_reported){std::atexit(report_a029_ec94_bcde_entries);ec94_bcde_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c4f9c uni_a029_0c4f9c_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c59e0_regs") || named(requested,"0x8c0c59e0")) {
        overrides.push_back({0x8c0c59e0u,call_a029_59e0_logged});
        if(!ec94_bcde_reported){std::atexit(report_a029_ec94_bcde_entries);ec94_bcde_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c59e0 uni_a029_0c59e0_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0c4d9c_regs") || named(requested,"0x8c0c4d9c")) {
        overrides.push_back({0x8c0c4d9cu,call_a029_4d9c_logged});
        if(!ec94_bcde_reported){std::atexit(report_a029_ec94_bcde_entries);ec94_bcde_reported=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0c4d9c uni_a029_0c4d9c_regs (explicit opt-in)\n");
    }
    if (named(requested,"uni_a029_0a2060_regs") || named(requested,"0x8c0a2060")) {
        overrides.push_back({0x8c0a2060u,[](dream::sh4::Ctx& c,dream::Memory& m) {
            kofxi::call_a029_event_dispatch(c,m);
        }});
        static bool registered=false;
        if(!registered){std::atexit(report_a029_event_dispatch_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c0a2060 uni_a029_0a2060_regs (explicit opt-in)\n");
    }
    if (std::getenv("KOFXI_C_CREATION_CHAIN")) {
        overrides.push_back({0x8C0967F0u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            const auto guest=[](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) { dream::sh4::call_guest_indirect(c,m,target); };
            kofxi::call_creation_effect(ctx, memory, guest);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c0967f0 uni_creation_effect_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C096AB0u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            const auto guest=[](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) { dream::sh4::call_guest_indirect(c,m,target); };
            kofxi::call_creation_projectile(ctx, memory, guest);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c096ab0 uni_creation_projectile_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C06EDDCu, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            const auto guest=[](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) { dream::sh4::call_guest_indirect(c,m,target); };
            kofxi::call_effect_action_update(ctx, memory, guest);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c06eddc uni_effect_action_update_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C06EAE4u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            const auto guest=[](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) { dream::sh4::call_guest_indirect(c,m,target); };
            kofxi::call_projectile_action_update(ctx, memory, guest);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c06eae4 uni_projectile_action_update_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C0A377Au, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            kofxi::call_descriptor_fighter_context(ctx, memory);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c0a377a uni_descriptor_fighter_context_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C0A3806u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            kofxi::call_parent_actor_context(ctx, memory);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c0a3806 uni_parent_actor_context_cpu\n"); reported=true; }
        }});
        overrides.push_back({0x8C0D0C60u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            kofxi::call_indexed_parent_context(ctx, memory);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c0d0c60 uni_indexed_parent_context_cpu\n"); reported=true; }
        }});
        if (!named(requested,"uni_a029_08d170_regs") && !named(requested,"0x8c08d170"))
        overrides.push_back({0x8C08D170u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            kofxi::call_creation_counter(ctx, memory);
            static bool reported=false;
            if (!reported) { std::fprintf(stderr,"kofxi C override entered: 0x8c08d170 uni_creation_counter_cpu\n"); reported=true; }
        }});
        std::fprintf(stderr,"kofxi C override selected: experimental creation chain CPU contracts and shared C stages; original allocators/internal callees\n");
    }
    if (std::getenv("KOFXI_C_SEC4_CREATION_CALLERS")) {
        overrides.push_back({0x8C097EA0u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            kofxi::call_sec4_a002(ctx, memory, [](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) {
                dream::sh4::call_guest_indirect(c, m, target);
            });
            static bool reported = false;
            if (!reported) { std::fprintf(stderr, "kofxi C override entered: 0x8c097ea0 uni_script_a002_cpu\n"); reported = true; }
        }});
        overrides.push_back({0x8C097F58u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            kofxi::call_sec4_a003(ctx, memory, [](dream::sh4::Ctx& c, dream::Memory& m, std::uint32_t target) {
                dream::sh4::call_guest_indirect(c, m, target);
            });
            static bool reported = false;
            if (!reported) { std::fprintf(stderr, "kofxi C override entered: 0x8c097f58 uni_script_a003_cpu\n"); reported = true; }
        }});
        std::fprintf(stderr, "kofxi C override selected: A002/A003 CPU callers; native creation helpers\n");
    }
    if (std::getenv("KOFXI_C_SEC4_A000")) {
        overrides.push_back({0x8C097E38u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            kofxi::call_sec4_a000(ctx, memory);
            std::fprintf(stderr, "kofxi C override entered: 0x8c097e38 uni_script_a000\n");
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x8c097e38 uni_script_a000\n");
    }
    if (std::getenv("KOFXI_C_RESOURCE_GATE")) {
        overrides.push_back({0x8C07E94Cu, call_command_resources_logged});
        std::fprintf(stderr, "kofxi C override selected: 0x8c07e94c uni_command_resources_available\n");
    }
    if (std::getenv("KOFXI_C_CANCEL_CLASSIFICATION")) {
        overrides.push_back({0x8C07EE94u, call_cancel_classification_logged});
        std::fprintf(stderr, "kofxi C override selected: 0x8c07ee94 uni_action_cancel_classification\n");
    }
    // Experimental opt-in until the complete regression corpus is accepted.
    if (std::getenv("KOFXI_C_ACTION_CLASSIFICATION")) {
        overrides.push_back({0x8C0B6388u, call_action_classification_logged});
        std::fprintf(stderr, "kofxi C override selected: 0x8c0b6388 uni_action_classification\n");
    }
    if (selected(requested, "uni_team_resource_raw")) {
        overrides.push_back({0x8C0A5A50u, call_team_resource_raw_logged});
        std::fprintf(stderr, "kofxi C override selected: 0x8c0a5a50 uni_team_resource_raw\n");
    }
    // Contact: the module behind the three contact cells and the input cell, all of which pass the
    // differential (180/180/180/600 frames) and the per-frame sample comparison, so it joins the
    // default boot. Everything else stays opt-in by name until its own cells pass the same way.
    if (!translated_baseline && (default_boot || selected(requested, "uni_normal_attack_is_far"))) {
        overrides.push_back({kNormalAttackIsFar, call_normal_attack_is_far});
        std::fprintf(stderr,
                     "kofxi C override selected: 0x%08x uni_normal_attack_is_far\n",
                     kNormalAttackIsFar);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_record_contact_pair"))) {
        overrides.push_back({kRecordContactPair, call_record_contact_pair});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_record_contact_pair\n",
                     kRecordContactPair);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_combat_scaled_parameter"))) {
        overrides.push_back({kCombatScaledParameter, call_combat_scaled_parameter});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_combat_scaled_parameter\n",
                     kCombatScaledParameter);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_combat_receiver_scale"))) {
        overrides.push_back({kCombatReceiverScale, call_combat_receiver_scale});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_combat_receiver_scale\n",
                     kCombatReceiverScale);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_combat_damage_bucket_scale"))) {
        overrides.push_back({kCombatDamageBucketScale, call_combat_damage_bucket_scale});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_combat_damage_bucket_scale\n",
                     kCombatDamageBucketScale);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_combat_compute_damage_effect"))) {
        overrides.push_back({kCombatComputeDamageEffect, call_combat_compute_damage_effect});
        std::fprintf(stderr,
                     "kofxi C override selected: 0x%08x uni_combat_compute_damage_effect\n",
                     kCombatComputeDamageEffect);
    }
    if (!translated_baseline &&
        (default_boot || selected(requested, "uni_script_a006"))) {
        // A006 (0x8C098094): la primera hoja del Sec4 que el juego ejecuta en
        // C.  Verificada contra el SH-4 con 262.144 casos (todos los valores
        // del operando x cuatro estados de los flags): retorno, accesos
        // ordenados y RAM final coinciden.  Ver
        // docs/research/runtime/f4-sec4-opcode-lift-2026-10-22.md.
        overrides.push_back({0x8C098094u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a006(ctx.r[4], ctx.r[5], ctx.r[6]);
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a006\n",
                         0x8C098094u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a006\n", 0x8C098094u);
    }
    // A033 (0x8C0997CC): escribe la Y del actor con el float de actor+0x94.
    // Verificada contra el SH-4 (983.280 casos: todos los valores del segundo
    // operando bajo cinco factores y diez factores limite) y con el
    // diferencial de partida en el arcade: 40 ejecuciones y RAM identica byte
    // a byte en los keyframes 3600..7200 contra el guest puro.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a033"))) {
        overrides.push_back({0x8C0997CCu, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            auto& dc = static_cast<dream::mem::DcMemory&>(memory);
            hal_mem_set_ram(dc.ram());
            // El original cobra 28 ciclos en la entrada y luego 9 (rama de la
            // base 0x8C21799A) o 1+7 (rama de 0x8C27CA82), mas 8 del rts; el
            // override tiene que contarlos igual o el muestreo por frame se
            // desfasa y el diferencial de partida no es comparable.
            ctx.cycles += dc.read16(ctx.r[4]) == 0u ? 44u : 45u;
            ctx.r[0] = uni_script_a033(ctx.r[4], ctx.r[5], ctx.r[6]);
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a033\n",
                         0x8C0997CCu);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a033\n", 0x8C0997CCu);
    }
    // A031 (0x8C099684) y A03A (0x8C099A48): los dos handlers que usan el
    // forwarder 0x8C096792, ya resuelto en C. El verificador compara el coste
    // exacto por caso: A031 32 sin forwarder, 38 + forwarder; A03A 34 +
    // forwarder; forwarder 49 en la rama de tabla y 60/62 en la de contexto.
    // Entran solo por nombre: no hay diferencial de partida natural ni acción
    // alcanzada sin forzar, así que no se seleccionan en default_boot ni en
    // `all` (la regla de excluded_from_all). Ver
    // docs/research/runtime/r02-forwarder-2026-11-08.md.
    if (!translated_baseline && named(requested, "uni_script_a031")) {
        overrides.push_back({0x8C099684u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a031(ctx.r[4], ctx.r[5], ctx.r[6], nullptr);
            ctx.cycles += uni_script_a031_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a031\n",
                         0x8C099684u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a031\n", 0x8C099684u);
    }
    if (!translated_baseline && named(requested, "uni_script_a03a")) {
        overrides.push_back({0x8C099A48u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a03a(ctx.r[4], ctx.r[5], ctx.r[6], nullptr);
            ctx.cycles += uni_script_a03a_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a03a\n",
                         0x8C099A48u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a03a\n", 0x8C099A48u);
    }
    // A042 (0x8C09A126): levanta el bit 2 de object+0x438 y no consume
    // operandos. Verificada contra el SH-4 con los 256 valores del byte y con
    // el diferencial de arcade: 205 ejecuciones en 7300 frames y RAM identica
    // byte a byte en los cinco keyframes.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a042"))) {
        overrides.push_back({0x8C09A126u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.cycles += 14u;
            ctx.r[0] = uni_script_a042(ctx.r[4], ctx.r[5], ctx.r[6]);
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a042\n",
                         0x8C09A126u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a042\n", 0x8C09A126u);
    }
    // A034 (0x8C099846): escribe en la tabla de halfwords de object+0x406.
    // A035 (0x8C099886): la misma tabla, pero suma. Ambas consumen dos
    // operandos. Verificadas contra el SH-4 (196.608 y 393.216 casos) y con
    // diferencial de partida: A034 70 ejecuciones y 6 capturas de RAM
    // identicas (Duck King gana el punto); A035 51 ejecuciones en el arcade.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a034"))) {
        overrides.push_back({0x8C099846u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.cycles += 28u;
            ctx.r[0] = uni_script_a034(ctx.r[4], ctx.r[5], ctx.r[6]);
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a034\n",
                         0x8C099846u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a034\n", 0x8C099846u);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a035"))) {
        overrides.push_back({0x8C099886u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.cycles += 30u;
            ctx.r[0] = uni_script_a035(ctx.r[4], ctx.r[5], ctx.r[6]);
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a035\n",
                         0x8C099886u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a035\n", 0x8C099886u);
    }
    // A022 (0x8C098D44): la tercera de la familia float; 47 ciclos. Aparece en
    // las acciones 207/210 de Tizoc; forzadas, 1 ejecucion y 5/5 capturas.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a022"))) {
        overrides.push_back({0x8C098D44u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a022(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 47u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a022\n",
                         0x8C098D44u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a022\n", 0x8C098D44u);
    }
    // A078 (0x8C09C8F8): bit 8 de object+0x410 y operando en +0x424; 22
    // ciclos. Aparece en 192/193 de Kula y 208 de Shen Woo; las tres forzadas,
    // 1 ejecucion y 5/5 capturas.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a078"))) {
        overrides.push_back({0x8C09C8F8u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a078(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 22u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a078\n",
                         0x8C09C8F8u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a078\n", 0x8C09C8F8u);
    }
    // A02F (0x8C0995EE): en la victoria de Duck King (acciones 256/257) y en
    // cualquier script con el bit 2 de object+0x438. El handler deja el coste
    // (17 en la rama de salto, 41 + callee en la que escribe) en un global.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a02f"))) {
        overrides.push_back({0x8C0995EEu, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a02f(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += uni_script_a02f_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a02f\n",
                         0x8C0995EEu);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a02f\n", 0x8C0995EEu);
    }
    // A01E (0x8C098B8A) y A021 (0x8C098CD6): dos mitades y la conversion
    // FTRC de float(op2) * float[object+0x94]. 47 ciclos cada una; las dos
    // tienen diferencial en la accion 209 de Silber (1 ejecucion, 5/5).
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a01e"))) {
        overrides.push_back({0x8C098B8Au, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a01e(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 47u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a01e\n",
                         0x8C098B8Au);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a01e\n", 0x8C098B8Au);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a021"))) {
        overrides.push_back({0x8C098CD6u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a021(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 47u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a021\n",
                         0x8C098CD6u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a021\n", 0x8C098CD6u);
    }
    // A03F (0x8C099E34): rama condicional y helper 0x8C0A4B3C; 12 o 39
    // ciclos segun la mascara 0x02 (bit 1), puestos por el handler en un global.
    // Opt-in hasta medir la rama de llamada en partida; las notas previas
    // confundian esta puerta con la mascara 0x04 de A042.
    if (!translated_baseline && selected(requested, "uni_script_a03f")) {
        overrides.push_back({0x8C099E34u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a03f(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += uni_script_a03f_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a03f cycles=%u branch=%s\n",
                         0x8C099E34u, uni_script_a03f_cycles,
                         uni_script_a03f_cycles == 39u ? "helper" : "skip");
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a03f\n", 0x8C099E34u);
    }
    // A093 (0x8C09D8E8): resuelve con 0x8C0A3806 y enciende bits; el coste
    // (64 o 66) lo deja el handler en un global. La accion 204 de Kensou se
    // alcanza con su LDM (qcb,hcf+E): 31 ejecuciones y 3/3 capturas.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a093"))) {
        overrides.push_back({0x8C09D8E8u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a093(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += uni_script_a093_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a093\n",
                         0x8C09D8E8u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a093\n", 0x8C09D8E8u);
    }
    // A060 (0x8C09B860) y A061 (0x8C09B892): bit 19 de u32[object+0x270].
    // A060 tiene diferencial sintetico (accion 207 forzada: 1 ejecucion y 5/5
    // capturas identicas); A061 queda opt-in porque su accion se detiene en el
    // A01A(65535,2) y no llega al clear.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a060"))) {
        overrides.push_back({0x8C09B860u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a060(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 14u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a060\n",
                         0x8C09B860u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a060\n", 0x8C09B860u);
    }
    if (!translated_baseline && selected(requested, "uni_script_a061")) {
        overrides.push_back({0x8C09B892u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a061(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 14u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a061\n",
                         0x8C09B892u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a061\n", 0x8C09B892u);
    }
    // A04D (0x8C09A92C): byte object+0x39F &= ~operando. Diferencial sintetico
    // (accion 217 forzada: 1 ejecucion y 5/5 capturas identicas); entra al
    // boot por defecto cobrando los 23 ciclos del bloque.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a04d"))) {
        overrides.push_back({0x8C09A92Cu, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a04d(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 23u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a04d\n",
                         0x8C09A92Cu);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a04d\n", 0x8C09A92Cu);
    }
    // A011 (0x8C0987CC): u16[object+0x42E] = operando | 0xF000. Verificada
    // contra el SH-4 (65.536 casos) y con el diferencial de versus: 6
    // ejecuciones y las 8 capturas identicas; cobra los 22 ciclos del bloque.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a011"))) {
        overrides.push_back({0x8C0987CCu, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a011(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 22u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a011\n",
                         0x8C0987CCu);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a011\n", 0x8C0987CCu);
    }
    // A009 (0x8C09811A): escribe el byte del operando en 0x8C369E9C + indice
    // (bits 2..3 de object+0xDC). Verificada contra el SH-4 (262.144 casos) y
    // con el diferencial de versus: 5 ejecuciones y las 7 capturas identicas;
    // cobra los 40 ciclos (22 + 5 + 13 del helper).
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a009"))) {
        overrides.push_back({0x8C09811Au, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a009(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += 40u;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a009\n",
                         0x8C09811Au);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a009\n", 0x8C09811Au);
    }
    // A075 (0x8C09C6B8): compara el reloj de ronda con una referencia segun un
    // modo y guarda el valor (o marca el centinela). Verificada contra el SH-4
    // (784 casos) y con el diferencial de arcade: 515 ejecuciones y los 30
    // keyframes identicos; cobra el coste exacto del camino.
    if (!translated_baseline && (default_boot || selected(requested, "uni_script_a075"))) {
        overrides.push_back({0x8C09C6B8u, [](dream::sh4::Ctx& ctx, dream::Memory& memory) {
            hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(memory).ram());
            ctx.r[0] = uni_script_a075(ctx.r[4], ctx.r[5], ctx.r[6]);
            ctx.cycles += uni_script_a075_cycles;
            std::fprintf(stderr, "kofxi C override entered: 0x%08x uni_script_a075\n",
                         0x8C09C6B8u);
        }});
        std::fprintf(stderr, "kofxi C override selected: 0x%08x uni_script_a075\n", 0x8C09C6B8u);
    }
    if (selected(requested, "uni_select_input_action")) {        overrides.push_back({kInputActionSelector, call_select_input_action});
        std::fprintf(stderr,
                     "kofxi C override selected: 0x%08x uni_select_input_action\n",
                     kInputActionSelector);
    }
    if (selected(requested, "uni_action_candidate_consume_pending_f2")) {
        overrides.push_back({kActionCandidatePendingF2, call_action_candidate_pending_f2});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_consume_pending_f2\n",
            kActionCandidatePendingF2);
    }
    if (selected(requested, "uni_action_candidate_consume_pending_f4")) {
        overrides.push_back({kActionCandidatePendingF4, call_action_candidate_pending_f4});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_consume_pending_f4\n",
            kActionCandidatePendingF4);
    }
    if (selected(requested, "uni_action_candidate_input_08000100")) {
        overrides.push_back({kActionCandidateInput, call_action_candidate_input});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_08000100\n",
            kActionCandidateInput);
    }
    if (selected(requested, "uni_action_candidate_input_080d10")) {
        overrides.push_back({kActionCandidateInputD10, call_action_candidate_input_d10});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080d10\n",
            kActionCandidateInputD10);
    }
    if (selected(requested, "uni_action_candidate_input_080a6c")) {
        overrides.push_back({kActionCandidateInputA6C, call_action_candidate_input_a6c});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080a6c\n",
            kActionCandidateInputA6C);
    }
    if (selected(requested, "uni_action_candidate_input_080cd0")) {
        overrides.push_back({kActionCandidateInputCD0, call_action_candidate_input_cd0});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080cd0\n",
            kActionCandidateInputCD0);
    }
    if (selected(requested, "uni_action_candidate_input_080842")) {
        overrides.push_back({kActionCandidateInput842, call_action_candidate_input_842});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080842\n",
            kActionCandidateInput842);
    }
    if (selected(requested, "uni_action_candidate_input_080dd0")) {
        overrides.push_back({kActionCandidateInputDD0, call_action_candidate_input_dd0});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080dd0\n",
            kActionCandidateInputDD0);
    }
    if (selected(requested, "uni_action_candidate_input_state_flags")) {
        overrides.push_back({kActionCandidateInputStateFlags,
            call_action_candidate_input_state_flags});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_state_flags\n",
            kActionCandidateInputStateFlags);
    }
    if (selected(requested, "uni_action_candidate_input_080034")) {
        overrides.push_back({kActionCandidateInput0034, call_action_candidate_input_0034});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_080034\n",
            kActionCandidateInput0034);
    }
    if (selected(requested, "uni_action_candidate_input_07ffd8")) {
        overrides.push_back({kActionCandidateInputFFD8, call_action_candidate_input_ffd8});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_07ffd8\n",
            kActionCandidateInputFFD8);
    }
    if (selected(requested, "uni_action_candidate_input_state_94")) {
        overrides.push_back({kActionCandidateState94, call_action_candidate_state94});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_state_94\n",
            kActionCandidateState94);
    }
    if (selected(requested, "uni_action_candidate_input_078768")) {
        overrides.push_back({kActionCandidateInput078768,
            call_action_candidate_input_078768});
        std::fprintf(stderr,
            "kofxi C override selected: 0x%08x uni_action_candidate_input_078768\n",
            kActionCandidateInput078768);
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_request_transfer"))) {
        overrides.push_back({0x8C055784u, call_request_transfer_override});
        std::fprintf(stderr, "kofxi C override selected: 0x8c055784 uni_request_transfer\n");
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_request_confirm"))) {
        overrides.push_back({0x8C0556F0u, call_request_confirm_override});
        std::fprintf(stderr, "kofxi C override selected: 0x8c0556f0 uni_request_confirm\n");
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_request_send"))) {
        overrides.push_back({0x8C05567Cu, call_request_send_override});
        std::fprintf(stderr, "kofxi C override selected: 0x8c05567c uni_request_send\n");
    }
    if (!translated_baseline && (default_boot || selected(requested, "uni_request_consumer"))) {
        overrides.push_back({0x8C04B3D4u, call_request_consumer_override});
        std::fprintf(stderr, "kofxi C override selected: 0x8c04b3d4 uni_request_consumer\n");
    }
    // This handler remains explicit opt-in until its integrated coverage is
    // established. Selecting `all` alone must not silently activate it.
    if (named(requested,"uni_extra_aux_noop") || named(requested,"0x8c084c14")) {
        overrides.push_back({0x8c084c14u,call_extra_aux_noop_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_aux_noop_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c084c14 uni_extra_aux_noop (explicit opt-in)\n");
    }
    if (named(requested,"uni_extra_aux_reset_float1") || named(requested,"0x8c084c2e")) {
        overrides.push_back({0x8c084c2eu,call_extra_aux_reset_float1_logged});
        static bool registered=false;
        if(!registered){std::atexit(report_aux_reset_entries);registered=true;}
        std::fprintf(stderr,"kofxi C override selected: 0x8c084c2e uni_extra_aux_reset_float1 (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_scaled_pair_relative") || named(requested, "0x8c083c20")) {
        overrides.push_back({0x8C083C20u, call_extra_scaled_pair_relative_logged});
        static bool registered = false;
        if (!registered) { std::atexit(report_relative_entries); registered = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083c20 uni_extra_scaled_pair_relative (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_raw_channel16") || named(requested, "0x8c0839e8")) {
        overrides.push_back({0x8C0839E8u, call_extra_raw_channel16_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_raw_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c0839e8 uni_extra_raw_channel16 (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_flag4_channel16") || named(requested, "0x8c083cf2")) {
        overrides.push_back({0x8C083CF2u, call_extra_flag4_channel16_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_flag4_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083cf2 uni_extra_flag4_channel16 (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_scaled_channel256") || named(requested, "0x8c083a70")) {
        overrides.push_back({0x8C083A70u, call_extra_scaled_channel256_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_scale256_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083a70 uni_extra_scaled_channel256 (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_scaled_pair16") || named(requested, "0x8c083afc")) {
        overrides.push_back({0x8C083AFCu, call_extra_scaled_pair16_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_pair_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083afc uni_extra_scaled_pair16 (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_reset_channel") || named(requested, "0x8c083966")) {
        overrides.push_back({0x8C083966u, call_extra_reset_channel_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_reset_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083966 uni_extra_reset_channel (explicit opt-in)\n");
    }
    if (named(requested, "uni_extra_scaled_channel16") || named(requested, "0x8c083b9c")) {
        overrides.push_back({0x8C083B9Cu, call_extra_scaled_channel16_logged});
        static bool registered_report = false;
        if (!registered_report) { std::atexit(report_extra_entries); registered_report = true; }
        std::fprintf(stderr, "kofxi C override selected: 0x8c083b9c uni_extra_scaled_channel16 (explicit opt-in)\n");
    }
    // R03 extended trace: the noop extras/0 and the five observed primary Sec10
    // handlers. Explicit opt-in by name or address; never default_boot or `all`.
    {
        struct ObservedEntry {
            const char* name;
            std::uint32_t address;
            dream::sh4::GuestFn fn;
        };
        const ObservedEntry observed[] = {
            {"uni_extra_noop",             0x8C08394Cu, call_observed_dispatch_0},
            {"uni_sec10_record_nop",       0x8C084E7Cu, call_observed_dispatch_1},
            {"uni_sec10_record_type0_w0",  0x8C084E96u, call_observed_dispatch_2},
            {"uni_sec10_record_type2_w0",  0x8C084F4Au, call_observed_dispatch_3},
            {"uni_sec10_record_type2_w2",  0x8C08506Cu, call_observed_dispatch_4},
            {"uni_sec10_record_type2_w4",  0x8C085234u, call_observed_dispatch_5},
        };
        for (const ObservedEntry& entry : observed) {
            char wide[16];
            std::snprintf(wide, sizeof wide, "0x%08x", entry.address);
            if (named(requested, entry.name) || named(requested, wide)) {
                overrides.push_back({entry.address, entry.fn});
                ensure_observed_dispatch_report();
                std::fprintf(stderr,
                    "kofxi C override selected: 0x%08x %s (explicit opt-in)\n",
                    entry.address, entry.name);
            }
        }
    }
    if (requested && *requested && !default_boot && !translated_baseline && overrides.empty())
        std::fprintf(stderr, "kofxi C override: no matching function in KOFXI_C_FUNCS=%s\n",
                     requested);
    if (default_boot)
        std::fprintf(stderr, "kofxi C override: default boot configuration, request tramo, the "
                             "transcribed movement batch, the contact module and the combat pipeline adapted\n");
    if (translated_baseline)
        std::fprintf(stderr, "kofxi C override: translated baseline selected (KOFXI_C_FUNCS=none)\n");
    if (!translated_baseline) {
        for (const auto& body : kTranscribedMovement) {
            char wide[16];
            char short_form[16];
            std::snprintf(wide, sizeof wide, "0x%08x", body.address);
            std::snprintf(short_form, sizeof short_form, "0x%x", body.address);
            // `all` means every override validated on both layers, which for a transcribed group is
            // its default_enabled set: a body whose branches no tested script reaches stays opt-in.
            if ((body.default_enabled && (default_boot || named(requested, "all"))) ||
                named(requested, "uni_transcribed_movement") || named(requested, body.name) ||
                named(requested, wide) || named(requested, short_form)) {
                overrides.push_back({body.address, body.fn});
                std::fprintf(stderr, "kofxi C override selected: 0x%08x %s (transcribed movement batch)\n",
                             body.address, body.name);
            }
        }
    }
    if (!translated_baseline) {
        for (const auto& body : kTranscribedInput) {
            char wide[16];
            char short_form[16];
            std::snprintf(wide, sizeof wide, "0x%08x", body.address);
            std::snprintf(short_form, sizeof short_form, "0x%x", body.address);
            if ((body.default_enabled && (default_boot || named(requested, "all"))) ||
                named(requested, "uni_transcribed_input") || named(requested, body.name) ||
                named(requested, wide) || named(requested, short_form)) {
                overrides.push_back({body.address, body.fn});
                std::fprintf(stderr, "kofxi C override selected: 0x%08x %s (transcribed input batch)\n",
                             body.address, body.name);
            }
        }
    }
    dream::sh4::set_function_overrides(overrides);
}
