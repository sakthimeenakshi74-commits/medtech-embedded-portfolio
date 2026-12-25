import math

mpu = monitor.Machine["sysbus.i2c1.mpu6050"]
adc = monitor.Machine["sysbus.adc1"]

# ---------------- ADC / temperature ----------------
ADC_CHANNEL   = 1        # PA1
VREF_MV       = 3300
FULL_SCALE    = 4095
OFFSET_MV     = 500      # TMP36: 500 mV at 0 C
MV_PER_C      = 10       # TMP36: 10 mV per C

auto_temp = False
temp_tick = 0

def temp_to_raw(celsius):
    mv = OFFSET_MV + MV_PER_C * celsius
    mv = max(0, min(VREF_MV, mv))                       # stay inside 0..3.3 V
    return int(mv * FULL_SCALE / VREF_MV)

def adc_feed(raw):
    adc.WriteDoubleWord(0x4C, int(raw))

def set_temp(celsius):
    raw = temp_to_raw(celsius)
    adc_feed(raw)
    print("[TEMP-SIM] %.1f C -> raw %d" % (celsius, raw))

# ---------------- MPU6050 ----------------
regs = {
    0x75: 0x68,  # WHO_AM_I
    0x6B: 0x40,  # PWR_MGMT_1 (starts in sleep mode)
    0x3B: 0x00, 0x3C: 0x00,
    0x3D: 0x00, 0x3E: 0x00,
    0x3F: 0x40, 0x40: 0x00,  # Z = 0x4000 = +16384 = +1 g
}

current_reg = 0x75
auto_wave = False
tick = 0

def update_accel_regs(ax, ay, az):
    regs[0x3B] = (ax >> 8) & 0xFF
    regs[0x3C] = ax & 0xFF
    regs[0x3D] = (ay >> 8) & 0xFF
    regs[0x3E] = ay & 0xFF
    regs[0x3F] = (az >> 8) & 0xFF
    regs[0x40] = az & 0xFF

def on_data_received(data):
    global current_reg, tick, temp_tick
    if len(data) == 1:
        current_reg = data[0]

        # Start of a new sample: the firmware reads 0x3B first
        if current_reg == 0x3B:
            if auto_wave:
                tick += 1
                ax = int(8000 * math.sin(tick * 0.2))
                ay = int(8000 * math.cos(tick * 0.2))
                update_accel_regs(ax, ay, 16384)

            if auto_temp:
                temp_tick += 1
                celsius = 31.0 + 7.0 * math.sin(temp_tick * 0.05)   # 24..38 C
                adc_feed(temp_to_raw(celsius))

        mpu.Reset()
        mpu.EnqueueResponseByte(regs.get(current_reg, 0x00))

    elif len(data) >= 2:
        current_reg = data[0]
        regs[current_reg] = data[1]
        print("[MPU6050-SIM] Wrote 0x%02X to reg 0x%02X" % (data[1], data[0]))

mpu.DataReceived += on_data_received

# ---------------- Monitor commands ----------------
def mc_set_accel(x, y, z):
    global auto_wave
    auto_wave = False
    update_accel_regs(int(x), int(y), int(z))
    print("[MPU6050-SIM] Set Accel -> X=%d, Y=%d, Z=%d" % (int(x), int(y), int(z)))

def mc_accel_wave(enable):
    global auto_wave
    auto_wave = bool(int(enable))
    print("[MPU6050-SIM] Auto sine-wave = %s" % str(auto_wave))

def mc_set_temp(celsius):
    global auto_temp
    auto_temp = False
    set_temp(float(celsius))

def mc_temp_wave(enable):
    global auto_temp
    auto_temp = bool(int(enable))
    print("[TEMP-SIM] Auto temperature wave = %s" % str(auto_temp))

set_temp(25.0)
