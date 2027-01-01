#!/usr/bin/env python3
"""Compile the MT6797 cold-start policy in isolation and exercise PPM limits."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]
src = root / 'drivers/misc/mediatek/base/power/mt6797'
header = (src / 'mt_hotplug_strategy_internal.h').read_text()
algo = (src / 'mt_hotplug_strategy_algo.c').read_text()
defs = '\n'.join(line for line in header.splitlines() if line.startswith(
    ('#define HPS_BIG_CLUSTER_ID', '#define HPS_TIMER_INTERVAL_MS')))
types = header[header.index('struct hps_cluster_info {'):header.index('typedef struct hps_ctxt_struct')]
policy = algo[algo.index('#define HPS_ACTION_HEAVY_TASK'):algo.index('void hps_check_base_limit(')]
prelude = """
#include <assert.h>
typedef long long s64;
#define min(a,b) ((a) < (b) ? (a) : (b))
"""
tests = """
static struct hps_cluster_info c[3];
static hps_sys_t sys = { .cluster_num = 3, .cluster_info = c, .action_id = 0xE1 };

static void request(int now, int expect)
{
    c[0].target_core_num = 4;
    c[1].target_core_num = 0;
    c[2].target_core_num = 1;
    hps_defer_big_start(&sys, 500, now);
    assert(c[2].target_core_num == (unsigned)expect);
    assert(c[1].target_core_num == 1u - expect);
}

int main(void)
{
    unsigned int a,b,x,y,z,t;
    c[0].limit_value = c[1].limit_value = 4;
    c[2].limit_value = 2;
    request(0, 0);
    request(1, 0);
    request(40, 0);
    request(79, 0);
    request(80, 1);
    request(120, 1);
    c[2].target_core_num = 0;
    hps_defer_big_start(&sys, 0, 140);
    request(160, 0);
    c[2].base_value = 1;
    request(161, 1);
    c[2].base_value = 0;
    c[2].online_core_num = 1;
    request(162, 1);
    c[2].online_core_num = 0;
    sys.root_cluster_id = 2;
    request(163, 1);
    sys.root_cluster_id = 0;
    sys.action_id = 0xF00;
    request(164, 1);
    sys.action_id = 0xE1;
    request(165, 0);
    for (a=0; a<=4; a++) for (b=0; b<=4; b++)
    for (x=0; x<=a; x++) for (y=0; y<=b; y++)
    for (z=0; z<=2; z++) for (t=0; t<=1100; t+=50) {
        c[0].limit_value=a; c[1].limit_value=b;
        c[0].target_core_num=x; c[1].target_core_num=y; c[2].target_core_num=z;
        big_request_ms=-1;
        hps_defer_big_start(&sys,t,1000);
        assert(c[0].target_core_num>=x && c[0].target_core_num<=a);
        assert(c[1].target_core_num>=y && c[1].target_core_num<=b);
        assert(c[0].target_core_num+c[1].target_core_num+c[2].target_core_num==x+y+z);
        assert(c[2].target_core_num==((t>(a+b)*100 || x+y+z>a+b) ? z : 0));
    }
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'hps'
    subprocess.run(['cc', '-std=gnu89', '-Wall', '-Wextra', '-Werror',
                    '-x', 'c', '-', '-o', str(exe)],
                   input='\n'.join([prelude, defs, types, policy, tests]), text=True, check=True)
    subprocess.run([exe], check=True)
print('PASS: cold start, reset, bypass and 15525 target/limit/TLP combinations')
