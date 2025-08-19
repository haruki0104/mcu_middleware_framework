#!/usr/bin/env python3
"""
MCU Middleware Framework 構建腳本
支援TI C2000和STM32平台的跨平台構建
使用Makefile構建系統
"""

import os
import sys
import argparse
import subprocess
import json
from pathlib import Path

class MCUBuilder:
    def __init__(self):
        self.script_dir = Path(__file__).parent
        self.project_root = self.script_dir.parent.parent
        self.build_dir = self.project_root / "build"
        self.config_file = self.script_dir / "build_config.json"
        self.load_config()
    
    def load_config(self):
        """載入構建配置"""
        default_config = {
            "platforms": {
                "TI_C2000": {
                    "toolchain_path": "/opt/ti/ccs/tools/compiler/ti-cgt-c2000",
                    "c2000ware_path": "/opt/ti/c2000/C2000Ware",
                    "supported_mcus": ["F28P55x", "F28P65x"],
                    "default_mcu": "F28P55x"
                },
                "STM32": {
                    "toolchain_path": "/usr/bin",
                    "stm32cube_path": "/opt/STM32Cube/Repository/STM32Cube_FW_G4_V1.5.0",
                    "supported_mcus": ["STM32G474xx", "STM32F407xx"],
                    "default_mcu": "STM32G474xx"
                }
            },
            "build_types": ["Debug", "Release"],
            "default_build_type": "Debug"
        }
        
        if self.config_file.exists():
            with open(self.config_file, 'r') as f:
                self.config = json.load(f)
        else:
            self.config = default_config
            self.save_config()
    
    def save_config(self):
        """儲存構建配置"""
        with open(self.config_file, 'w') as f:
            json.dump(self.config, f, indent=2)
    
    def setup_build_directory(self, platform, mcu, build_type):
        """設置構建目錄"""
        build_path = self.build_dir / f"{platform}_{mcu}_{build_type}"
        build_path.mkdir(parents=True, exist_ok=True)
        return build_path
    
    def generate_make_command(self, platform, mcu, build_type, build_path):
        """生成Make命令"""
        make_env = os.environ.copy()
        make_args = [
            "make",
            f"TARGET_PLATFORM={platform}",
            f"TARGET_MCU={mcu}",
            f"BUILD_TYPE={build_type}"
        ]
        
        # 平台特定參數
        platform_config = self.config["platforms"][platform]
        
        if platform == "TI_C2000":
            make_env.update({
                "TI_C2000_TOOLCHAIN_PATH": platform_config['toolchain_path'],
                "C2000WARE_PATH": platform_config['c2000ware_path']
            })
        elif platform == "STM32":
            make_env.update({
                "ARM_TOOLCHAIN_PATH": platform_config['toolchain_path'],
                "STM32CUBE_HAL_PATH": platform_config['stm32cube_path']
            })
        
        return make_args, make_env
    
    def build_project(self, platform, mcu, build_type, clean=False, examples=True, applications=True, app_name=None, use_rtos=False):
        """構建專案"""
        print(f"Building for {platform} {mcu} ({build_type})")
        
        # 設置構建目錄
        build_path = self.setup_build_directory(platform, mcu, build_type)
        
        # 清理構建目錄
        if clean and build_path.exists():
            import shutil
            shutil.rmtree(build_path)
            build_path.mkdir(parents=True)
        
        # 生成Make配置
        make_cmd, make_env = self.generate_make_command(platform, mcu, build_type, build_path)
        if not examples:
            make_cmd.append("BUILD_EXAMPLES=OFF")
        if not applications:
            make_cmd.append("BUILD_APPLICATIONS=OFF")
        if app_name:
            make_cmd.append(f"BUILD_APPS={app_name}")
        if use_rtos and platform == "TI_C2000":
            make_cmd.append("USE_TI_RTOS=1")
        
        # 如果指定了特定應用程序
        if app_name:
            make_cmd = [
                "make",
                f"TARGET_PLATFORM={platform}",
                f"TARGET_MCU={mcu}",
                f"BUILD_TYPE={build_type}",
                "-f", "makefiles/applications.mk",
                app_name
            ]
        
        print(f"Running: {' '.join(make_cmd)}")
        
        try:
            # 構建專案 (直接在build_system目錄中執行make)
            subprocess.run(make_cmd, cwd=self.script_dir, env=make_env, check=True)
            
            print(f"Build successful! Output in: {build_path}")
            return True
            
        except subprocess.CalledProcessError as e:
            print(f"Build failed: {e}")
            return False
    
    def list_platforms(self):
        """列出支援的平台"""
        print("Supported platforms:")
        for platform, config in self.config["platforms"].items():
            print(f"  {platform}:")
            print(f"    MCUs: {', '.join(config['supported_mcus'])}")
            print(f"    Default MCU: {config['default_mcu']}")
            print()
    
    def flash_firmware(self, platform, mcu, build_type, firmware_path=None):
        """燒錄韌體"""
        build_path = self.build_dir / f"{platform}_{mcu}_{build_type}"
        
        if not build_path.exists():
            print(f"Build directory not found: {build_path}")
            return False
        
        if platform == "TI_C2000":
            return self.flash_ti_c2000(build_path, firmware_path)
        elif platform == "STM32":
            return self.flash_stm32(build_path, firmware_path)
        else:
            print(f"Flash not supported for platform: {platform}")
            return False
    
    def flash_ti_c2000(self, build_path, firmware_path):
        """燒錄TI C2000韌體"""
        if firmware_path is None:
            # 尋找.out文件 (在bin子目錄中)
            bin_dir = build_path / "bin"
            out_files = list(bin_dir.glob("*.out")) if bin_dir.exists() else []
            if not out_files:
                print("No .out file found in build directory")
                return False
            firmware_path = out_files[0]
        
        # 使用uniflash或DSS燒錄
        flash_cmd = [
            "uniflash.sh",
            "-ccxml", "/path/to/target.ccxml",
            "-program", str(firmware_path),
            "-verify", str(firmware_path)
        ]
        
        print(f"Flashing TI C2000: {' '.join(flash_cmd)}")
        try:
            subprocess.run(flash_cmd, check=True)
            print("Flash successful!")
            return True
        except subprocess.CalledProcessError as e:
            print(f"Flash failed: {e}")
            return False
    
    def flash_stm32(self, build_path, firmware_path):
        """燒錄STM32韌體"""
        if firmware_path is None:
            # 尋找.hex文件 (在bin子目錄中)
            bin_dir = build_path / "bin"
            hex_files = list(bin_dir.glob("*.hex")) if bin_dir.exists() else []
            if not hex_files:
                print("No .hex file found in build directory")
                return False
            firmware_path = hex_files[0]
        
        # 使用openocd或st-flash燒錄
        flash_methods = [
            # 嘗試使用st-flash
            ["st-flash", "write", str(firmware_path), "0x8000000"],
            # 嘗試使用openocd
            ["openocd", "-f", "interface/stlink.cfg", "-f", "target/stm32g4x.cfg",
             "-c", "program {} verify reset exit".format(firmware_path)]
        ]
        
        for flash_cmd in flash_methods:
            print(f"Trying to flash STM32: {' '.join(flash_cmd)}")
            try:
                subprocess.run(flash_cmd, check=True)
                print("Flash successful!")
                return True
            except (subprocess.CalledProcessError, FileNotFoundError):
                continue
        
        print("All flash methods failed")
        return False

def main():
    parser = argparse.ArgumentParser(description="MCU Middleware Framework Build Tool (Makefile-based)")
    parser.add_argument("--platform", choices=["TI_C2000", "STM32"], 
                       help="Target platform")
    parser.add_argument("--mcu", help="Target MCU")
    parser.add_argument("--build-type", choices=["Debug", "Release"], 
                       default="Debug", help="Build type")
    parser.add_argument("--clean", action="store_true", 
                       help="Clean build directory")
    parser.add_argument("--no-examples", action="store_true", 
                       help="Don't build examples")
    parser.add_argument("--applications", action="store_true", 
                       help="Build applications")
    parser.add_argument("--no-applications", action="store_true", 
                       help="Don't build applications")
    parser.add_argument("--app-name", help="Build specific application")
    parser.add_argument("--rtos", action="store_true", 
                       help="Build with TI-RTOS support (TI C2000 only)")
    parser.add_argument("--list", action="store_true", 
                       help="List supported platforms")
    parser.add_argument("--flash", action="store_true", 
                       help="Flash firmware after build")
    parser.add_argument("--firmware", help="Firmware file to flash")
    
    args = parser.parse_args()
    
    builder = MCUBuilder()
    
    if args.list:
        builder.list_platforms()
        return
    
    if not args.platform:
        print("Error: --platform is required")
        builder.list_platforms()
        return
    
    # 設定預設MCU
    if not args.mcu:
        args.mcu = builder.config["platforms"][args.platform]["default_mcu"]
        print(f"Using default MCU: {args.mcu}")
    
    # 驗證MCU支援
    supported_mcus = builder.config["platforms"][args.platform]["supported_mcus"]
    if args.mcu not in supported_mcus:
        print(f"Error: MCU {args.mcu} not supported for platform {args.platform}")
        print(f"Supported MCUs: {', '.join(supported_mcus)}")
        return
    
    # 處理特殊模式
    if args.applications:
        # 只構建應用程序
        success = builder.build_project(
            args.platform, 
            args.mcu, 
            args.build_type,
            clean=args.clean,
            examples=False,
            applications=True,
            app_name=args.app_name,
            use_rtos=args.rtos
        )
    else:
        # 正常構建
        success = builder.build_project(
            args.platform, 
            args.mcu, 
            args.build_type,
            clean=args.clean,
            examples=not args.no_examples,
            applications=not args.no_applications,
            app_name=args.app_name,
            use_rtos=args.rtos
        )
    
    if not success:
        sys.exit(1)
    
    # 燒錄韌體
    if args.flash:
        flash_success = builder.flash_firmware(
            args.platform, 
            args.mcu, 
            args.build_type,
            args.firmware
        )
        if not flash_success:
            sys.exit(1)

if __name__ == "__main__":
    main()
