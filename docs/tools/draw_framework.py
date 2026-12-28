from PIL import Image, ImageDraw, ImageFont
import os

OUT = r'D:\deepseek-harness\default-workspace\OmnissiahLink_2027_Framework\docs\architecture.png'
FONT = r'C:\Windows\Fonts\msyh.ttc'
FONT_B = r'C:\Windows\Fonts\msyhbd.ttc'

W, H = 1800, 1050
img = Image.new('RGB', (W, H), (246, 248, 252))
d = ImageDraw.Draw(img)
f_title = ImageFont.truetype(FONT_B, 38)
f_box = ImageFont.truetype(FONT_B, 24)
f_n = ImageFont.truetype(FONT, 18)
f_s = ImageFont.truetype(FONT, 16)

d.text((40, 26), '2027 电控任务 01：BSP / Module / Application 框架', font=f_title, fill=(25,35,50))
d.text((40, 80), '业务不直接调用 HAL；外设统一接口；FreeRTOS 任务解耦；换 MCU 只改 bsp/port。', font=f_n, fill=(90,105,120))

def box(x1,y1,x2,y2,title,sub,color,fill=(255,255,255)):
    d.rounded_rectangle([x1,y1,x2,y2], radius=14, fill=fill, outline=color, width=3)
    tw=d.textlength(title,font=f_box)
    d.text(((x1+x2-tw)/2,y1+12),title,font=f_box,fill=(25,35,50))
    if sub:
        sw=d.textlength(sub,font=f_s)
        d.text(((x1+x2-sw)/2,y1+48),sub,font=f_s,fill=(80,95,110))

box(50, 145, 570, 300, 'Application', 'control / comm / logger / display / health', (37,99,235), (239,246,255))
box(50, 345, 570, 505, 'Module', 'TB6612 / Encoder / OLED / Gray', (5,150,105), (240,255,248))
box(50, 550, 570, 710, 'BSP', 'common / port / UART / I2C / CAN / SPI / TIM / GPIO / PWM', (120,60,190), (250,245,255))
box(50, 755, 570, 885, 'HAL / CubeMX', '厂商库；bsp/port 负责句柄与引脚绑定', (120,120,120), (245,245,245))

for y in (300, 505, 710):
    d.line([(310,y),(310,y+45)], fill=(80,90,110), width=4)
    d.polygon([(310,y+45),(303,y+32),(317,y+32)], fill=(80,90,110))

# FreeRTOS tasks table on right
d.rounded_rectangle([640, 140, 1740, 610], radius=16, fill=(255,255,255), outline=(80,80,100), width=3)
d.text((670, 160), 'FreeRTOS 任务', font=f_box, fill=(25,35,50))
tasks = [
    ('control', '6', '1 ms', '256 word', 'cmd 队列 / 事件组'),
    ('comm', '5', '事件 + 5ms', '256 word', 'UART 信号量 / CAN 队列'),
    ('logger', '3', '日志队列 + 10ms', '192 word', 'log 队列'),
    ('display', '2', '100 ms', '160 word', '事件组'),
    ('health', '1', '500 ms', '128 word', '事件组 / 日志'),
]
d.text((675, 220), '任务', font=f_n, fill=(90,105,120))
d.text((870, 220), '优先级', font=f_n, fill=(90,105,120))
d.text((1010, 220), '周期/触发', font=f_n, fill=(90,105,120))
d.text((1240, 220), '栈', font=f_n, fill=(90,105,120))
d.text((1420, 220), '通信', font=f_n, fill=(90,105,120))
for i, row in enumerate(tasks):
    y = 270 + i*62
    d.rounded_rectangle([665, y-8, 1710, y+42], radius=8, fill=(246,248,252), outline=(220,225,235))
    d.text((680, y), row[0], font=f_n, fill=(25,35,50))
    d.text((875, y), row[1], font=f_n, fill=(25,35,50))
    d.text((1010, y), row[2], font=f_n, fill=(25,35,50))
    d.text((1240, y), row[3], font=f_n, fill=(25,35,50))
    d.text((1420, y), row[4], font=f_n, fill=(25,35,50))

# bottom rules
d.rounded_rectangle([50, 925, 1740, 1005], radius=12, fill=(255,245,220), outline=(230,180,80), width=2)
d.text((75, 940), '检查：', font=f_box, fill=(150,100,20))
d.text((180, 942), 'Application/Module 不出现 HAL_；BSP 头文件不包含 HAL 类型；失败返回 bsp_err_t；ISR 只发队列/信号量。', font=f_s, fill=(80,95,110))

img.save(OUT, quality=95)
print(OUT, img.size)
