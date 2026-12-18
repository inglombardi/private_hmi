# Modular code for C/C++

https://www.delcomproducts.com/productdetails.aspx?ProductNum=890603

https://www.delcomproducts.com/productdetails.aspx?ProductNum=890604

https://www.delcomproducts.com/productdetails.aspx?ProductNum=890610

# Modular code for Python 

https://www.delcomproducts.com/productdetails.aspx?ProductNum=890602


### Check version

python -c "import usb, sys; print(sys.version); print(getattr(usb, '__version__', 'unknown')); print(usb.__file__)"



## First Check

PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> & "c:\Users\39348\AppData\Local\Programs\Python\Python313\python.exe" -m pip install --upgrade pip hidapi
Requirement already satisfied: pip in C:\Users\39348\AppData\Local\Programs\Python\Python313\Lib\site-packages (26.2)
Collecting pip
  Downloading pip-26.3.1-py3-none-any.whl.metadata (4.6 kB)
Collecting hidapi
  Downloading hidapi-0.16.0-cp313-cp313-win_amd64.whl.metadata (4.0 kB)
Downloading pip-26.3.1-py3-none-any.whl (2.0 MB)
   ━━━━━━━ 2.0/2.0  816.0    0:00:02
           MB       kB/s            
Downloading hidapi-0.16.0-cp313-cp313-win_amd64.whl (67 kB)
Installing collected packages: pip, hidapi
  Attempting uninstall: pip
    Found existing installation: pip 26.2
    Uninstalling pip-26.2:
      Successfully uninstalled pip-26.2
Successfully installed hidapi-0.16.0 pip-26.3.1
PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> & "c:\Users\39348\AppData\Local\Programs\Python\Python313\python.exe" -c "import hid; print(hid.__file__)"
C:\Users\39348\AppData\Local\Programs\Python\Python313\Lib\site-packages\hid.cp313-win_amd64.pyd
PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom> @'ducts_706601_F_SN_240893> 
>> import hid
>> 
>> devs = hid.enumerate(0x0FC5, 0xB080)
>> print(f"Trovate {len(devs)} interfacce/collection:")
>> for i, d in enumerate(devs):
>>     print(
>>         f"[{i}] path={d.get('path')} | iface={d.get('interface_number')} | "
>>         f"usage_page=0x{d.get('usage_page', 0):04X} | usage=0x{d.get('usage', 0):04X} | "
>>         f"serial={d.get('serial_number')} | prod={d.get('product_string')}"
>>     )
>> '@ | & "c:\Users\39348\AppData\Local\Programs\Python\Python313\python.exe" -
Trovate 6 interfacce/collection:
[0] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col01#6&412acd0&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}' | iface=0 | usage_page=0xFF00 | usage=0x0000 | serial=240897 | prod=USB FS IO
[1] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col02#6&412acd0&0&0001#{4d1e55b2-f16f-11cf-88cb-001111000030}' | iface=0 | usage_page=0x0001 | usage=0x0005 | serial=240897 | prod=USB FS IO
[2] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col03#6&412acd0&0&0002#{4d1e55b2-f16f-11cf-88cb-001111000030}\\KBD' | iface=0 | usage_page=0x0001 | usage=0x0006 | serial=240897 | prod=USB FS IO
[3] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col04#6&412acd0&0&0003#{4d1e55b2-f16f-11cf-88cb-001111000030}' | iface=0 | usage_page=0x0001 | usage=0x0002 | serial=240897 | prod=USB FS IO
[4] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col05#6&412acd0&0&0004#{4d1e55b2-f16f-11cf-88cb-001111000030}' | iface=0 | usage_page=0x0001 | usage=0x0080 | serial=240897 | prod=USB FS IO
[5] path=b'\\\\?\\HID#VID_0FC5&PID_B080&Col06#6&412acd0&0&0005#{4d1e55b2-f16f-11cf-88cb-001111000030}' | iface=0 | usage_page=0x000C | usage=0x0001 | serial=240897 | prod=USB FS IO
PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> 








PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> @'
>> import hid
>> 
>> devs = [d for d in hid.enumerate(0x0FC5, 0xB080) if d.get("usage_page") == 0xFF00]
>> if not devs:
>>     print("Nessuna collection vendor-defined (0xFF00) trovata.")
>>     raise SystemExit(1)
>> 
>> d = devs[0]
>> print("Apro:", d.get("path"))
>> h = hid.device()
>> try:
>>     h.open_path(d["path"])
>>     for cmd, length in [(100, 9), (104, 17)]:
>>         try:
>>             res = h.get_feature_report(cmd, length)
>>             print(f"cmd={cmd}, len={length} -> {[hex(x) for x in res]}")
>>         except Exception as e:
>>             print(f"cmd={cmd}, len={length} errore: {e}")
>> finally:
>>     h.close()
>> '@ | & "c:\Users\39348\AppData\Local\Programs\Python\Python313\python.exe" -
Apro: b'\\\\?\\HID#VID_0FC5&PID_B080&Col01#6&412acd0&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}'
cmd=100, len=9 -> ['0xff', '0x0', '0x0', '0x8', '0x0', '0x0', '0x0', '0x0', '0x0']
cmd=104, len=17 -> ['0x7', '0x0', '0x0', '0x0', '0x47', '0xc', '0x4', '0x19', '0x1', '0xad', '0x3', '0x0', '0x1e', '0xc', '0xe6', '0xb']
PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> 




PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> @'
>> import time, hid
>> 
>> devs = [d for d in hid.enumerate(0x0FC5, 0xB080) if d.get("usage_page") == 0xFF00]
>> h = hid.device()
>> h.open_path(devs[0]["path"])
>> h.set_nonblocking(1)
>> 
>> prev = None
>> try:
>>     print("Premi e rilascia il bottone (Ctrl+C per uscire)...")
>>     while True:
>>         res = h.get_feature_report(100, 9)
>>         snap = tuple(res[:4])
>>         if snap != prev:
>>             p0, p1, clk, p2 = snap
>>             print(f"P0=0x{p0:02x} ({p0:08b}) | P1=0x{p1:02x} ({p1:08b}) | CLK=0x{clk:02x} | P2=0x{p2:02x} ({p2:08b})")
>>             prev = snap
>>         time.sleep(0.02)
>> finally:
>>     h.close()
>> '@ | & "c:\Users\39348\AppData\Local\Programs\Python\Python313\python.exe" -
Premi e rilascia il bottone (Ctrl+C per uscire)...
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x08 (00001000)
P0=0xff (11111111) | P1=0x00 (00000000) | CLK=0x00 | P2=0x00 (00000000)
PS C:\Users\39348\PycharmProjects\AAA_Tool_development_workspace\Tool_Development\Safety_Button_Delcom_Products_706601_F_SN_240893> 