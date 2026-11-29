/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar. */
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <mender/application-storage.h>
#define K_FOREVER -1
#define MENDER_OK 0
static int application_nvs_owner_lock,depth,calls,init_calls,init_result,read_result,write_result;
static bool application_nvs_mounted;
static struct {unsigned sector_size;} mender_storage_nvs_handle;
static unsigned observed_key;
static size_t observed_length;
static int k_mutex_lock(int *p,int timeout)
{assert(p==&application_nvs_owner_lock && timeout==K_FOREVER && !depth);++depth;return 0;}
static void k_mutex_unlock(int *p){assert(p==&application_nvs_owner_lock && depth==1);--depth;}
static int mender_storage_init_impl(bool mount_only)
{assert(mount_only && depth==1);++init_calls;if(!init_result)application_nvs_mounted=true;return init_result;}
static int nvs_read(void *p,unsigned key,void *out,size_t n)
{assert(p==&mender_storage_nvs_handle && depth==1);++calls;observed_key=key;observed_length=n;memset(out,0x55,n);return read_result;}
static int nvs_write(void *p,unsigned key,const void *data,size_t n)
{assert(p==&mender_storage_nvs_handle && depth==1 && data);++calls;observed_key=key;observed_length=n;return write_result;}
#include "../../src/platform/storage/zephyr/nvs/application-records.inc"
int main(void)
{
    struct mender_storage_app_namespace ns={.first_key=0x7000,.key_count=4,.minimum_write=16,.maximum_record=128};
    uint8_t data[129]={0};
    assert(mender_storage_app_read(&ns,0,data,128)==-ENODEV && !calls);
    assert(mender_storage_app_write(&ns,0,data,128)==-ENODEV && !calls);
    init_result=-EIO;assert(mender_storage_app_init(&ns)==-EIO && init_calls==1 && !depth);
    init_result=0;mender_storage_nvs_handle.sector_size=143;
    assert(mender_storage_app_init(&ns)==-ENOSPC && init_calls==2 && !depth);
    mender_storage_nvs_handle.sector_size=144;assert(!mender_storage_app_init(&ns) && init_calls==2);
    read_result=write_result=16;
    for(unsigned i=0;i<ns.key_count;i++){
        assert(mender_storage_app_read(&ns,i,data,16)==16 && observed_key==0x7000+i && observed_length==16 && !depth);
        assert(!mender_storage_app_write(&ns,i,data,16) && observed_key==0x7000+i && !depth);
    }
    int saved=calls;
    assert(mender_storage_app_init(NULL)==-EINVAL);
    assert(mender_storage_app_read(&ns,4,data,16)==-EINVAL);
    assert(mender_storage_app_read(&ns,0,NULL,16)==-EINVAL);
    assert(mender_storage_app_read(&ns,0,data,0)==-EINVAL);
    assert(mender_storage_app_read(&ns,0,data,129)==-EINVAL);
    assert(mender_storage_app_write(&ns,0,data,15)==-EINVAL);
    assert(mender_storage_app_write(&ns,0,NULL,16)==-EINVAL);
    struct mender_storage_app_namespace bad=ns;
    bad.first_key=0xff;assert(mender_storage_app_init(&bad)==-EINVAL);
    bad=ns;bad.first_key=0xfffe;bad.key_count=3;assert(mender_storage_app_init(&bad)==-EINVAL);
    bad=ns;bad.key_count=0;assert(mender_storage_app_init(&bad)==-EINVAL);
    bad=ns;bad.minimum_write=0;assert(mender_storage_app_init(&bad)==-EINVAL);
    bad=ns;bad.minimum_write=129;assert(mender_storage_app_init(&bad)==-EINVAL);
    assert(calls==saved);
    int errors[]={-ENOENT,-EIO,-ENOSPC};
    for(unsigned i=0;i<sizeof(errors)/sizeof(errors[0]);i++){
        read_result=write_result=errors[i];assert(mender_storage_app_read(&ns,0,data,128)==errors[i]);
        assert(mender_storage_app_write(&ns,0,data,16)==errors[i] && !depth);
    }
    read_result=129;assert(mender_storage_app_read(&ns,0,data,128)==129);
    write_result=0;assert(!mender_storage_app_write(&ns,0,data,16));
    write_result=15;assert(mender_storage_app_write(&ns,0,data,16)==-EIO);
    ns.first_key=0xffff;ns.key_count=1;read_result=16;
    assert(mender_storage_app_read(&ns,0,data,16)==16 && observed_key==0xffff);
    puts("PASS generic existing-owner application storage: allocation, reserved keys, bounds, mount/geometry, locking and uncertain I/O");
}
