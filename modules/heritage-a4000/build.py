#!/usr/bin/env python3
# Rebuild from source: unzip A-Series-main.zip and extract SDK tarball, then pass roots.
import argparse, pathlib, subprocess, concurrent.futures
p=argparse.ArgumentParser()
p.add_argument('--upstream',type=pathlib.Path,required=True)
p.add_argument('--sdk',type=pathlib.Path,required=True)
p.add_argument('--zig',type=pathlib.Path,required=True)
p.add_argument('--jobs',type=int,default=5)
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parent
src=a.upstream.resolve();sdk=a.sdk.resolve();zig=a.zig.resolve()
smu='third_party/s-mu2000/src'
files=[f'{smu}/compat/compat.cpp']+[f'{smu}/mame/cpu/{name}.cpp' for name in 'sh sh2 sh2_jit sh7042 sh_adc sh_bsc sh_cmt sh_dmac sh_intc sh_mtu sh_port sh_sci'.split()]+[f'{smu}/mame/sound/{n}.cpp' for n in ('swp30','swp30_jit')]+[f'src/{n}.cpp' for n in ('a4000','aieb1','rs7000lcd/sed1335','rs7000lcd/png_writer','fat_volume','folder_disk','sfs_volume','made_disk')]
for arch in ['native','arm64','arm32']:
 out=root/'build'/arch;out.mkdir(parents=True,exist_ok=True)
 cc=['g++'] if arch=='native' else [str(zig),'c++','-target', 'aarch64-linux-gnu.2.28' if arch=='arm64' else 'arm-linux-gnueabihf.2.31']+([] if arch=='arm64' else ['-mcpu=cortex_a17'])
 fl=['-std=c++20','-O2','-fPIC','-pthread','-I'+smu,'-I'+smu+'/compat','-I'+smu+'/mame/sound','-Isrc','-I'+str(sdk/'framework')]
 fs=files+([f'{smu}/compat/a64asm.cpp'] if arch=='arm64' else [])
 def obj(f):
  o=out/(f.replace('/','_')+'.o');subprocess.run(cc+fl+['-c',f,'-o',str(o)],cwd=src,check=True);return str(o)
 with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex: objs=list(ex.map(obj,fs))
 subprocess.run(cc+fl+['-shared',str(root/'Heritage.cpp'),*objs,'-Wl,--version-script='+str(sdk/'tools/exports.map'),'-o',str(out/f'a4000-{arch}.so')],cwd=src,check=True)
