SET C51INC=D:\Local\Keil_v5\C51\Inc;D:\Local\Keil_v5\C51\Inc\DWIN
SET C51LIB=D:\Local\Keil_v5\C51\Lib
SET CPU_TYPE=T5
SET CPU_VENDOR=DWIN
SET UV2_TARGET=Target 1
SET CPU_XTAL=0x00A8C000
"D:\Local\Keil_v5\C51\BIN\A51.EXE" @".\obj\STARTU~1._IA"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\main.__i"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\sys.__i"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\uart.__i"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\Led.__i"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\i2c.__i"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\SAVE_D~1.__I"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\FUNC_H~1.__I"
"D:\Local\Keil_v5\C51\BIN\C51.EXE" @".\obj\login.__i"
"D:\Local\Keil_v5\C51\BIN\LX51.EXE" @".\obj\T5L51.lnp"
"D:\Local\Keil_v5\C51\BIN\OHX51.EXE" ".\obj\T5L51" HEX
.\1.bat
