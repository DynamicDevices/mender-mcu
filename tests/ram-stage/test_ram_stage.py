#!/usr/bin/env python3
"""Actual RAM-stage C with allocator faults and sanitizer bounds tests.

Platform flash calls are fixtures, not hardware acceptance. Assisted-by: Briar.
"""
from pathlib import Path
import importlib.util
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('hooks', ROOT / 'tests/application-hooks/test_hooks.py')
hooks = importlib.util.module_from_spec(spec)
spec.loader.exec_module(hooks)
source = (ROOT / 'src/core/image-ram-stage.c').read_text()
source = '\n'.join(line for line in source.splitlines() if not line.startswith('#include'))
header = (ROOT / 'src/include/image-ram-stage.h').read_text()
header = '\n'.join(line for line in header.splitlines() if line != '#include <mender/utils.h>')
stubs = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
typedef int mender_err_t;
enum { MENDER_OK=0, MENDER_FAIL=-1 };
static bool fail_alloc;
static unsigned allocations;
static void *mender_malloc(size_t n) {
    if (fail_alloc) return NULL;
    void *p=malloc(n); if (p) allocations++; return p;
}
static void mender_free(void *p) { if (p) allocations--; free(p); }
'''
platform = r'''
static mender_image_ram_stage_t ram_stage;
struct flash_img_context { int unused; };
static unsigned flash_calls;
static int flash_result;
#define mender_log_error(...) ((void)0)
#define mender_log_info(...) ((void)0)
static int flash_img_buffered_write(struct flash_img_context *h, const void *p, size_t n, bool flush) {
    (void)h; (void)p; (void)n; assert(flush); flash_calls++; return flash_result;
}
'''
tests = r'''
int main(void) {
    unsigned char bytes[8]={1,2,3,4,5,6,7,8};
    mender_image_ram_stage_t s={0};
    assert(mender_image_ram_stage_begin(NULL,8,true,0)==MENDER_FAIL);
    assert(!mender_image_ram_stage_active(NULL));
    assert(mender_image_ram_stage_write(NULL,bytes,0,1)==MENDER_FAIL);
    assert(mender_image_ram_stage_begin(&s,8,false,0)==MENDER_OK && !s.buf);
    assert(mender_image_ram_stage_begin(&s,8,true,4)==MENDER_OK && !s.buf);
    assert(mender_image_ram_stage_begin(&s,0,true,0)==MENDER_OK && !s.buf);
    fail_alloc=true;
    assert(mender_image_ram_stage_begin(&s,8,true,0)==MENDER_OK && !s.buf);
    fail_alloc=false;
    assert(mender_image_ram_stage_begin(&s,8,true,0)==MENDER_OK && s.buf);
    assert(mender_image_ram_stage_write(&s,bytes,0,4)==MENDER_OK && s.length==4);
    assert(mender_image_ram_stage_write(&s,bytes,0,4)==MENDER_FAIL);
    assert(mender_image_ram_stage_write(&s,bytes,5,1)==MENDER_FAIL);
    assert(mender_image_ram_stage_write(&s,bytes,SIZE_MAX,2)==MENDER_FAIL);
    assert(mender_image_ram_stage_write(&s,bytes,4,SIZE_MAX)==MENDER_FAIL);
    assert(mender_image_ram_stage_write(&s,NULL,4,1)==MENDER_FAIL);
    assert(s.length==4 && !memcmp(s.buf,bytes,4));
    assert(mender_image_ram_stage_write(&s,bytes+4,4,4)==MENDER_OK && s.length==8);
    assert(mender_image_ram_stage_write(&s,bytes,8,1)==MENDER_FAIL);
    assert(mender_image_ram_stage_write(&s,bytes,8,0)==MENDER_OK);
    assert(!memcmp(s.buf,bytes,8));
    mender_image_ram_stage_reset(&s); mender_image_ram_stage_reset(&s);
    assert(!s.buf && !s.length && !s.capacity && allocations==0);
    struct flash_img_context h={0};
    assert(mender_image_ram_stage_begin(&ram_stage,8,true,0)==MENDER_OK);
    assert(mender_image_ram_stage_write(&ram_stage,bytes,0,4)==MENDER_OK);
    assert(mender_flash_close(&h)==MENDER_FAIL && flash_calls==0 && allocations==0);
    assert(mender_image_ram_stage_begin(&ram_stage,8,true,0)==MENDER_OK);
    assert(mender_image_ram_stage_write(&ram_stage,bytes,0,8)==MENDER_OK);
    assert(mender_flash_close(&h)==MENDER_OK && flash_calls==1 && allocations==0);
    assert(mender_image_ram_stage_begin(&ram_stage,8,true,0)==MENDER_OK);
    assert(mender_image_ram_stage_write(&ram_stage,bytes,0,8)==MENDER_OK);
    flash_result=-1;
    assert(mender_flash_close(&h)==MENDER_FAIL && flash_calls==2 && allocations==0);
    assert(mender_flash_close(NULL)==MENDER_FAIL && allocations==0);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='mender-ram-stage-') as tmp:
    binary = str(Path(tmp) / 'test')
    subprocess.run([os.environ.get('CC','cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-fno-pie', '-no-pie',
                    '-x','c','-', '-o',binary], input=stubs+header+source+platform+
                   hooks.function('src/platform/update_modules/zephyr/image/update-module.c',
                                  'mender_flash_close')+tests, text=True, check=True)
    subprocess.run([binary], check=True, timeout=30)
print('PASS actual-C RAM staging bounds, allocator faults, sequential chunks and close failures')
