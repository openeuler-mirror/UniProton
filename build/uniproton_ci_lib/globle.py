#!/usr/bin/env python3
# coding=utf-8
# The build entrance of UniProton.
# Copyright (c) 2009-2023 Huawei Technologies Co., Ltd. All rights reserved.

import os

build_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
home_path = os.path.dirname(build_dir)
config_dir = os.path.join(home_path,'config.xml')
kbuild_path = '%s/cmake/common/build_auxiliary_script' % home_path

cpus_ = {'all': ['clean', 'm4', 'raspi4', 'hi3093', 'hi3095', 'atlasa1', 'kp920', 'kp920_lite', 'kp950_lite', 'x86_64', 'rk3568_jailhouse', 'rk3588', 'ascend310b', 'uvp', 'rv64virt', 'ds-d1s', 'e2000q','visionfive2', 'd9_secure', 'sd3403'],
         'clean': ['clean'],
         'm4': ['m4'],
         'raspi4': ['raspi4'],
         'hi3093': ['hi3093'],
         'hi3095': ['hi3095'],
         'atlasa1': ['atlasa1'],
         'kp920': ['kp920'],
         'kp920_lite': ['kp920_lite'],
         'kp950_lite': ['kp950_lite'],
         'x86_64': ['x86_64'],
         'rk3568_jailhouse': ['rk3568_jailhouse'],
         'rk3588': ['rk3588'],
         'ascend310b': ['ascend310b'],
         'uvp': ['uvp'],
         'rv64virt': ['rv64virt'],
         'ds-d1s': ['ds-d1s'],
         'e2000q': ['e2000q'],
	     'milkvduol' : ['milkvduol'],
         'visionfive2' : ['visionfive2'],
	     'd9_secure': ['d9_secure'],
         'sd3403': ['sd3403'],
         'aarch64_xen': ['aarch64_xen'],
         'aarch64_qemu': ['aarch64_qemu']
         }

cpu_plat = {'m4': ['cortex'],
            'raspi4': ['armv8'],
            'hi3093': ['armv8'],
            'hi3095': ['armv8'],
            'atlasa1': ['armv8'],
            'kp920': ['armv8'],
            'kp920_lite': ['armv8'],
            'kp950_lite': ['armv8'],
            'x86_64': ['x86_64'],
            'rk3568_jailhouse': ['armv8'],
            'rk3588': ['armv8'],
            'ascend310b': ['armv8'],
            'uvp': ['x86_64'],
            'rv64virt': ['riscv64'],
            'ds-d1s': ['riscv64'],
            'e2000q': ['armv8'],
	        'milkvduol' : ['riscv64'],
            'visionfive2': ['riscv64'],
            'd9_secure': ['cortex_r5'],
            'sd3403': ['armv8'],
            'aarch64_xen': ['armv8'],
            'aarch64_qemu': ['armv8']
           }
