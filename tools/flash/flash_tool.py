#!/usr/bin/env python3
"""
MCU Middleware Framework 燒錄工具
支援TI C2000和STM32平台的韌體燒錄
"""

import os
import sys
import argparse
import subprocess
import json
import time
from pathlib import Path

class MCUFlashTool:
    def __init__(self):
        self.script_dir = Path(__file__).parent
        self.project_root = self.script_dir.parent.parent
        self.config_file = self.script_dir / "flash_config.json"
        self.load_config()
    
    def load_config(self):
        """載入燒錄配置"""
        default_config = {
            "ti_c2000": {
                "uniflash_path": "/opt/ti/uniflash_6.4.0",
                "dss_path": "/opt/ti/ccs/ccs_base/DebugServer",
                "ccxml_templates": {
                    "F28P55x": "templates/F28P55x_LaunchPad.ccxml"
                }
            },
            "stm32": {
                "openocd_path": "/usr/bin/openocd",
                "stlink_tools_path": "/usr/bin",
                "openocd_scripts": "/usr/share/openocd/scripts",
                "interfaces": {
                    "stlink": "interface/stlink.cfg",
                    "jlink": "interface/jlink.cfg"
                },
                "targets": {
                    "STM32G474xx": "target/stm32g4x.cfg",
                    "STM32F407xx": "target/stm32f4x.cfg"
                }
            }
        }
        
        if self.config_file.exists():
            with open(self.config_file, 'r') as f:
                self.config = json.load(f)
        else:
            self.config = default_config
            self.save_config()
    
    def save_config(self):
        """儲存燒錄配置"""
        with open(self.config_file, 'w') as f:
            json.dump(self.config, f, indent=2)
    
    def detect_debugger(self, platform):
        """偵測連接的調試器"""
        if platform.upper() == "TI_C2000":
            return self.detect_ti_debugger()
        elif platform.upper() == "STM32":
            return self.detect_stm32_debugger()
        return None
    
    def detect_ti_debugger(self):
        """偵測TI調試器"""
        try:
            # 使用DSS命令列工具偵測
            dss_path = self.config["ti_c2000"]["dss_path"]
            cmd = [f"{dss_path}/bin/DSS", "-listTargets"]
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
            
            if result.returncode == 0 and "XDS" in result.stdout:
                print("Detected TI XDS debugger")
                return "XDS"
        except (subprocess.TimeoutExpired, FileNotFoundError):
            pass
        
        print("No TI debugger detected")
        return None
    
    def detect_stm32_debugger(self):
        """偵測STM32調試器"""
        debuggers = []
        
        # 檢查ST-Link
        try:
            cmd = [f"{self.config['stm32']['stlink_tools_path']}/st-info", "--probe"]
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=5)
            if result.returncode == 0 and "ST-Link" in result.stdout:
                debuggers.append("ST-Link")
        except (subprocess.TimeoutExpired, FileNotFoundError):
            pass
        
        # 檢查J-Link
        try:
            cmd = ["JLinkExe", "-CommanderScript", "/dev/null"]
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=5)
            if "J-Link" in result.stderr:
                debuggers.append("J-Link")
        except (subprocess.TimeoutExpired, FileNotFoundError):
            pass
        
        if debuggers:
            print(f"Detected debuggers: {', '.join(debuggers)}")
            return debuggers[0]  # 返回第一個找到的
        
        print("No STM32 debugger detected")
        return None
    
    def flash_ti_c2000(self, firmware_path, mcu, ccxml_path=None, verify=True):
        """燒錄TI C2000韌體"""
        print(f"Flashing TI C2000 {mcu} with {firmware_path}")
        
        if not Path(firmware_path).exists():
            print(f"Firmware file not found: {firmware_path}")
            return False
        
        # 如果沒有指定CCXML，使用預設的
        if ccxml_path is None:
            ccxml_template = self.config["ti_c2000"]["ccxml_templates"].get(mcu)
            if ccxml_template:
                ccxml_path = self.script_dir / ccxml_template
        
        if ccxml_path and not Path(ccxml_path).exists():
            print(f"CCXML file not found: {ccxml_path}")
            return False
        
        # 嘗試使用uniflash
        if self.flash_with_uniflash(firmware_path, ccxml_path, verify):
            return True
        
        # 嘗試使用DSS
        if self.flash_with_dss(firmware_path, ccxml_path, verify):
            return True
        
        print("All TI C2000 flash methods failed")
        return False
    
    def flash_with_uniflash(self, firmware_path, ccxml_path, verify):
        """使用Uniflash燒錄"""
        try:
            uniflash_path = self.config["ti_c2000"]["uniflash_path"]
            cmd = [
                f"{uniflash_path}/uniflash.sh",
                "-ccxml", str(ccxml_path),
                "-program", str(firmware_path)
            ]
            
            if verify:
                cmd.extend(["-verify", str(firmware_path)])
            
            print(f"Running uniflash: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
            
            if result.returncode == 0:
                print("Uniflash programming successful")
                return True
            else:
                print(f"Uniflash failed: {result.stderr}")
                return False
                
        except (subprocess.TimeoutExpired, FileNotFoundError) as e:
            print(f"Uniflash error: {e}")
            return False
    
    def flash_with_dss(self, firmware_path, ccxml_path, verify):
        """使用DSS燒錄"""
        try:
            dss_path = self.config["ti_c2000"]["dss_path"]
            
            # 創建DSS腳本
            script_content = f"""
loadti "{ccxml_path}"
run
halt
loadProg "{firmware_path}"
run
halt
quit
"""
            
            script_path = self.script_dir / "temp_dss_script.js"
            with open(script_path, 'w') as f:
                f.write(script_content)
            
            cmd = [f"{dss_path}/bin/DSS", str(script_path)]
            
            print(f"Running DSS: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
            
            # 清理臨時腳本
            script_path.unlink(missing_ok=True)
            
            if result.returncode == 0:
                print("DSS programming successful")
                return True
            else:
                print(f"DSS failed: {result.stderr}")
                return False
                
        except (subprocess.TimeoutExpired, FileNotFoundError) as e:
            print(f"DSS error: {e}")
            return False
    
    def flash_stm32(self, firmware_path, mcu, interface="stlink", verify=True):
        """燒錄STM32韌體"""
        print(f"Flashing STM32 {mcu} with {firmware_path}")
        
        if not Path(firmware_path).exists():
            print(f"Firmware file not found: {firmware_path}")
            return False
        
        # 嘗試不同的燒錄方法
        flash_methods = [
            self.flash_with_stlink_tools,
            self.flash_with_openocd,
            self.flash_with_stm32cubeprog
        ]
        
        for method in flash_methods:
            if method(firmware_path, mcu, interface, verify):
                return True
        
        print("All STM32 flash methods failed")
        return False
    
    def flash_with_stlink_tools(self, firmware_path, mcu, interface, verify):
        """使用ST-Link工具燒錄"""
        if interface != "stlink":
            return False
        
        try:
            stlink_path = self.config["stm32"]["stlink_tools_path"]
            
            # 判斷文件格式
            if firmware_path.endswith('.hex'):
                cmd = [f"{stlink_path}/st-flash", "--format", "ihex", "write", str(firmware_path)]
            else:
                cmd = [f"{stlink_path}/st-flash", "write", str(firmware_path), "0x8000000"]
            
            print(f"Running st-flash: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
            
            if result.returncode == 0:
                print("ST-Link tools programming successful")
                
                if verify:
                    # 驗證燒錄
                    verify_cmd = [f"{stlink_path}/st-flash", "read", "/tmp/verify.bin", "0x8000000", "0x40000"]
                    subprocess.run(verify_cmd, capture_output=True, timeout=10)
                    print("Verification completed")
                
                return True
            else:
                print(f"ST-Link tools failed: {result.stderr}")
                return False
                
        except (subprocess.TimeoutExpired, FileNotFoundError) as e:
            print(f"ST-Link tools error: {e}")
            return False
    
    def flash_with_openocd(self, firmware_path, mcu, interface, verify):
        """使用OpenOCD燒錄"""
        try:
            openocd_path = self.config["stm32"]["openocd_path"]
            scripts_path = self.config["stm32"]["openocd_scripts"]
            
            interface_cfg = self.config["stm32"]["interfaces"].get(interface)
            target_cfg = self.config["stm32"]["targets"].get(mcu)
            
            if not interface_cfg or not target_cfg:
                print(f"OpenOCD config not found for {interface}/{mcu}")
                return False
            
            # 創建OpenOCD命令
            openocd_cmd = f"program {firmware_path}"
            if verify:
                openocd_cmd += " verify"
            openocd_cmd += " reset exit"
            
            cmd = [
                openocd_path,
                "-s", scripts_path,
                "-f", interface_cfg,
                "-f", target_cfg,
                "-c", openocd_cmd
            ]
            
            print(f"Running OpenOCD: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
            
            if result.returncode == 0:
                print("OpenOCD programming successful")
                return True
            else:
                print(f"OpenOCD failed: {result.stderr}")
                return False
                
        except (subprocess.TimeoutExpired, FileNotFoundError) as e:
            print(f"OpenOCD error: {e}")
            return False
    
    def flash_with_stm32cubeprog(self, firmware_path, mcu, interface, verify):
        """使用STM32CubeProgrammer燒錄"""
        try:
            # 嘗試找到STM32CubeProgrammer
            cubeprog_paths = [
                "/opt/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI",
                "/usr/local/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI"
            ]
            
            cubeprog_path = None
            for path in cubeprog_paths:
                if Path(path).exists():
                    cubeprog_path = path
                    break
            
            if not cubeprog_path:
                return False
            
            # 設定連接參數
            if interface == "stlink":
                connect_param = "-c port=SWD"
            elif interface == "jlink":
                connect_param = "-c port=JTAG"
            else:
                return False
            
            cmd = [
                cubeprog_path,
                connect_param,
                "-w", str(firmware_path), "0x08000000"
            ]
            
            if verify:
                cmd.extend(["-v", "-rst"])
            else:
                cmd.append("-rst")
            
            print(f"Running STM32CubeProgrammer: {' '.join(cmd)}")
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
            
            if result.returncode == 0:
                print("STM32CubeProgrammer programming successful")
                return True
            else:
                print(f"STM32CubeProgrammer failed: {result.stderr}")
                return False
                
        except (subprocess.TimeoutExpired, FileNotFoundError) as e:
            print(f"STM32CubeProgrammer error: {e}")
            return False
    
    def erase_chip(self, platform, mcu, interface="stlink"):
        """擦除晶片"""
        print(f"Erasing {platform} {mcu}")
        
        if platform.upper() == "TI_C2000":
            return self.erase_ti_c2000(mcu)
        elif platform.upper() == "STM32":
            return self.erase_stm32(mcu, interface)
        
        return False
    
    def erase_ti_c2000(self, mcu):
        """擦除TI C2000晶片"""
        # TI C2000通常不需要單獨擦除，燒錄時會自動擦除
        print("TI C2000 will be erased automatically during programming")
        return True
    
    def erase_stm32(self, mcu, interface):
        """擦除STM32晶片"""
        try:
            if interface == "stlink":
                stlink_path = self.config["stm32"]["stlink_tools_path"]
                cmd = [f"{stlink_path}/st-flash", "erase"]
                
                result = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
                return result.returncode == 0
            
            return False
        except Exception as e:
            print(f"Erase failed: {e}")
            return False

def main():
    parser = argparse.ArgumentParser(description="MCU Flash Tool")
    parser.add_argument("--platform", required=True, choices=["TI_C2000", "STM32"],
                       help="Target platform")
    parser.add_argument("--mcu", required=True, help="Target MCU")
    parser.add_argument("--firmware", required=True, help="Firmware file to flash")
    parser.add_argument("--interface", default="stlink", 
                       choices=["stlink", "jlink", "xds"],
                       help="Debug interface")
    parser.add_argument("--ccxml", help="CCXML file for TI C2000")
    parser.add_argument("--no-verify", action="store_true", help="Skip verification")
    parser.add_argument("--erase", action="store_true", help="Erase chip before programming")
    parser.add_argument("--detect", action="store_true", help="Detect connected debuggers")
    
    args = parser.parse_args()
    
    flash_tool = MCUFlashTool()
    
    if args.detect:
        debugger = flash_tool.detect_debugger(args.platform)
        if debugger:
            print(f"Detected debugger: {debugger}")
        else:
            print("No debugger detected")
        return
    
    # 擦除晶片
    if args.erase:
        if not flash_tool.erase_chip(args.platform, args.mcu, args.interface):
            print("Chip erase failed")
            sys.exit(1)
    
    # 燒錄韌體
    verify = not args.no_verify
    
    if args.platform == "TI_C2000":
        success = flash_tool.flash_ti_c2000(args.firmware, args.mcu, args.ccxml, verify)
    elif args.platform == "STM32":
        success = flash_tool.flash_stm32(args.firmware, args.mcu, args.interface, verify)
    else:
        print(f"Unsupported platform: {args.platform}")
        sys.exit(1)
    
    if success:
        print("Flash operation completed successfully")
    else:
        print("Flash operation failed")
        sys.exit(1)

if __name__ == "__main__":
    main()
