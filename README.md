# 嵌入式软件工程面试准备 — 智能车控制系统 & IAP Bootloader

> **关联项目**：`SmartCar_Control/`（智能车控制） + `Bootloader_Toolchain/`（启动加载器工具链）
>
> **主控芯片**：STM32F103ZET6（Cortex-M3, 72MHz, 512KB Flash, 64KB SRAM）
>
> **目标职位**：嵌入式软件工程师（MCU方向，1-3年经验）

---

## 目录

1. [项目概述](#一项目概述)
2. [硬件平台](#二硬件平台)
3. [软件架构](#三软件架构)
4. [控制系统](#四控制系统)
5. [姿态解算](#五姿态解算)
6. [PID控制器](#六pid控制器)
7. [IAP Bootloader](#七iap-bootloader)
8. [IIC通信](#八iic通信)
9. [MPU6050 IMU](#九mpu6050-imu)
10. [编码器测速](#十编码器测速)
11. [项目修复记录](#十一项目修复记录)
12. [面试高频问题](#十二面试高频问题)

---

## 一、项目概述

### 1.1 一句话介绍

> "这是一个基于 STM32F103ZET6 的智能车嵌入式系统，包含两套独立工程：智能车闭环控制系统和三段式 IAP Bootloader 工具链。核心是三环 PID 控制算法（速度环 + 串级方向环）、Mahony 四元数姿态解算、以及 USB/蓝牙双通道 YModem 远程固件升级方案。"

### 1.2 两个子项目

| 项目 | 路径 | 内容 |
|------|------|------|
| **SmartCar_Control** | `SmartCar_Control/` | 智能车运动控制：三环PID、姿态解算、电机驱动、传感器采集、OLED显示 |
| **Bootloader_Toolchain** | `Bootloader_Toolchain/` | 启动加载器生态：YModem协议、Flash分区管理、PC上位机发送工具 |

### 1.3 系统框图

```
┌──────────────────────────────────────────────────────────────────────┐
│                         SmartCar 控制系统                              │
│                                                                      │
│  目标速度 ──→ [速度PID] ──┬──→ 基础PWM ──┬──→ 左轮 = Base - Diff    │
│                           │              │                           │
│  目标角度 ──→ [外环PID] ──→ 目标角速度 ──→ [内环PID] ──→ 差速PWM ──┘   │
│      ↑         (角度)           ↑         (角速度)     右轮=Base+Diff │
│      │                         │                                     │
│   MPU6050_Yaw             MPU6050_GyroZ                               │
│   (Mahony滤波输出)         (原始陀螺仪Z轴)                             │
└──────────────────────────────────────────────────────────────────────┘
┌──────────────────────────────────────────────────────────────────────┐
│                     IAP Bootloader 升级流程                            │
│                                                                      │
│  上电 → KEY检测                                                      │
│   ├─ KEY1按住 → HC-06 AT透传模式（改名称/密码/波特率）                 │
│   ├─ KEY2按下 → 双通道升级                                            │
│   │    ├─ 同时发'C'到 USB-TTL(USART3) 和 蓝牙(USART2)                │
│   │    ├─ 轮询两路UART，先收到回复的通道激活                           │
│   │    ├─ YModem接收 → CRC32校验 → 跳转                               │
│   │    └─ 失败 → 备份区恢复旧固件                                     │
│   └─ 无按键 → 验证App (SP范围检查) → 跳转                              │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 二、硬件平台

### 2.1 核心器件

| 器件 | 型号 | 关键参数 |
|------|------|---------|
| **MCU** | STM32F103ZET6 | Cortex-M3, 72MHz, 512KB Flash, 64KB SRAM, LQFP-144 |
| **电机驱动** | TB6612FNG | 双路H桥, 每路1.2A连续, MOSFET低导通电阻 |
| **直流减速电机** | GA37-520 x2 | 减速比1:90, 额定6V, 带霍尔编码器 |
| **IMU** | MPU6050 (GY-521) | 三轴加速度±16g + 三轴陀螺仪±2000°/s, IIC接口 |
| **OLED** | SSD1306 0.96" | 128x64, IIC接口, 无需PWM背光 |
| **蓝牙** | HC-06 | Bluetooth 2.0 SPP, USART透明传输, 默认9600bps |
| **USB-TTL** | CH340G | 串口通信，用于有线固件升级 |

### 2.2 引脚分配

| 外设 | 接口模式 | 引脚 |
|------|---------|------|
| 电机PWM左 | TIM1_CH1 (PWM 10kHz) | PA8 |
| 电机PWM右 | TIM1_CH2 (PWM 10kHz) | PA9 |
| 编码器左 | TIM2 编码器模式 (TI1+TI2) | PA0, PA1 |
| 编码器右 | TIM3 编码器模式 (TI1+TI2) | PA6, PA7 |
| MPU6050 + OLED | 软件IIC (GPIO bit-bang) | PB6(SCL), PB7(SDA) |
| 调试串口 | USART1 (115200, 8N1) | PA9(TX), PA10(RX) |
| 蓝牙HC-06 | USART2 (9600, 8N1) | PA2(TX), PA3(RX) |
| 升级串口 | USART3 (115200, 8N1) | PB10(TX), PB11(RX) |
| 电机DIR1/2 | GPIO推挽输出 2MHz | PC0(左正), PC1(左反), PC2(右正), PC3(右反) |
| TB6612 STBY | GPIO推挽输出 | PC4 (高电平=使能) |
| 按键1/2 | GPIO输入 (上拉) | PE0, PE1 |
| LED | GPIO推挽输出 | PC13 (低电平亮) |
| MPU6050 INT | GPIO输入 | PB0 |

---

## 三、软件架构

### 3.1 四层模块化架构

```
┌──────────────────────────────────────────────────────┐
│                    App 应用层                          │
│   main.c (时间片轮询调度器)                            │
│   car_control.c (三环PID控制整车逻辑)                  │
├──────────────────────────────────────────────────────┤
│                 Algorithm 算法层                       │
│   pid.c (位置式/增量式/串级PID)                       │
│   filter.c (一阶低通滤波/限幅滤波)                    │
│   mahony.c (四元数Mahony AHRS姿态解算)                │
│   attitude.c (姿态接口层, 封装Mahony)                 │
├────────────────────┬─────────────────────────────────┤
│   Device 设备层     │   Driver 驱动层                  │
│   motor.c (电机)    │   timer.c (PWM/编码器模式)       │
│   encoder.c (编码器) │   uart.c (三路UART)             │
│   mpu6050.c (IMU)   │   iic.c (软件IIC bit-bang)      │
│   oled.c (SSD1306)  │   adc.c / gpio.c                │
└────────────────────┴─────────────────────────────────┘
┌──────────────────────────────────────────────────────┐
│            Bootloader (独立工程, 三段式IAP)             │
│   boot_main.c (双通道升级调度 + AT透传)                │
│   ymodem.c (YModem协议: SOH/STX + CRC16)              │
│   flash_if.c (Flash分区擦写 + 备份/回滚)               │
│   crc.c (CRC32查表法校验)                              │
└──────────────────────────────────────────────────────┘
```

### 3.2 时间片轮询调度

使用 SysTick 1ms 中断作为时基，主循环中通过 `millis()` 差值调度：

```c
while (1) {
    uint32_t now = millis();
    if (now - ts_ctrl >= 10)   { ts_ctrl = now; CarControl_Tick(); }  // 10ms PID
    if (now - ts_sense >= 50)  { ts_sense= now; on_sensor_tick(); }   // 50ms 传感器
    if (now - ts_disp >= 100)  { ts_disp = now; on_display_tick(); }  // 100ms OLED
    if (now - ts_debug >= 500) { ts_debug= now; on_debug_tick(); }    // 500ms 调试
}
```

| 任务 | 周期 | 内容 |
|------|------|------|
| PID控制 | 10ms | 读编码器 → 速度PID + 方向串级PID → 设PWM |
| 传感器 | 50ms | MPU6050姿态更新 |
| OLED显示 | 100ms | 刷新速度/角度/PWM数据 |
| 调试输出 | 500ms | UART打印遥测数据 |

### 3.3 为什么不用FreeRTOS？

项目采用时间片轮询而非RTOS，原因：

- **轻量**：控制逻辑简单固定，无需任务挂起/信号量等IPC机制
- **确定性**：每个任务周期固定，无调度抖动
- **资源**：节省RTOS内核开销（栈空间、上下文切换）
- **调试简单**：单线程执行流，断点跟踪容易

但如果系统复杂度增加（多传感器融合、通信协议栈、GUI），RTOS的优势就会显现。

---

## 四、控制系统

### 4.1 三环PID架构

系统包含三个PID控制器，形成两层控制结构：

```
速度环:
  目标速度(cm/s) → [位置式PID] → basePWM (基础PWM)
  反馈: 编码器正交解码(左+右)/2

方向串级环:
  外环(角度): 目标角度 → [位置式PID] → 目标角速度(°/s)
              反馈: Mahony滤波输出的yaw角
  内环(角速度): 目标角速度 → [位置式PID] → diffPWM (差速PWM)
                反馈: MPU6050 gyro_Z (°/s)

最终输出:
  PWM_LEFT  = basePWM - diffPWM
  PWM_RIGHT = basePWM + diffPWM
```

### 4.2 关键代码

```c
void CarControl_Tick(void)
{
    // 1. 读编码器 (每个周期复位后累加)
    int16_t enc_l = Encoder_Read(0);
    int16_t enc_r = Encoder_Read(1);
    Encoder_Reset(0); Encoder_Reset(1);
    int16_t enc_avg = (enc_l + enc_r) / 2;   // 平均速度

    // 2. 姿态解算 (Mahony四元数)
    Attitude_Data att;
    Attitude_Update(&att);

    // 读取陀螺仪Z轴(°/s)作为内环反馈
    float gyro_z = MPU6050_ReadGyroZ() / 16.4f;
    gyro_z = LPFilter_Update(&gyro_filter, gyro_z);  // 一阶低通 α=0.3

    // 3. 速度PID → basePWM (位置式)
    float base_pwm = PID_Positional(&speed_pid, target_pulse, enc_avg);

    // 4. 串级方向PID → diffPWM
    float diff_pwm = PID_Cascade_Calc(&dir_cascade,
                                       target_angle, att.yaw,
                                       gyro_z);

    // 5. 合成输出
    Motor_SetBoth((int16_t)(base_pwm - diff_pwm),
                  (int16_t)(base_pwm + diff_pwm));
}
```

### 4.3 PID参数

| 控制器 | Kp | Ki | Kd | 输出限幅 | 积分限幅 |
|--------|:--:|:--:|:--:|:---------:|:---------:|
| 速度环 | 2.0 | 0.15 | 0.08 | ±5000 | 300 |
| 方向外环(角度) | 8.0 | 0.0 | 0.5 | ±3000 | 200 |
| 方向内环(角速度) | 3.5 | 0.05 | 0.1 | ±3000 | 200 |

方向外环 Ki = 0（纯PD），原因是角度环本身无静差（位置反馈），积分反而可能引起超调。

### 4.4 速度环 vs 方向环——信号流解释

**速度环**（增量式输出）：目标速度与编码器反馈的差值经PID运算得到基础PWM，控制电机平均转速。编码器每10ms读取并复位。

**方向环**（串级）：角度偏差经外环PID得到目标角速度，再与实测角速度经内环PID得到差速值。差速加到左右轮上产生转向力矩。

**为什么差速转向有效**：左右轮速度不同产生偏航力矩。差速为正时右轮快于左轮，车体左转；差速为负时相反。结合内环陀螺仪，可以做到车体刚有偏转趋势就立刻纠正。

---

## 五、姿态解算

### 5.1 为什么需要Mahony滤波

初始版本使用简单的陀螺仪积分计算偏航角：

```c
// 原始方案——纯积分，严重漂移
yaw_angle += gyro_z * dt;  // 每次累加，误差不断累积
```

问题：陀螺仪有零偏误差，积分后误差累积，偏航角几秒内就会漂移数度。

改用 **Mahony AHRS 互补滤波算法** 后，利用加速度计的重力参考向量校正陀螺仪漂移。

### 5.2 算法原理

Mahony滤波器是一种**基于四元数的非线性互补滤波器**，运行在SO(3)特殊正交群上。

核心步骤：

```
1. 归一化加速度计读数
2. 从四元数估计重力方向 (vx, vy, vz)
3. 叉积: e = a_measured × v_estimated (误差 = 测量的重力 × 估计的重力)
4. PI补偿器: 误差经PI控制器修正陀螺仪读数
5. 四元数积分: 用修正后的角速度更新四元数
6. 四元数归一化
7. 从四元数提取欧拉角
```

关键代码：

```c
void Mahony_Update(Mahony_t *f, float ax, float ay, float az,
                   float gx, float gy, float gz)
{
    // 1. 归一化加速度计
    float norm = sqrtf(ax*ax + ay*ay + az*az);
    ax /= norm; ay /= norm; az /= norm;

    // 2. 从四元数估计重力向量
    vx = 2*(qb*qd - qa*qc);
    vy = 2*(qa*qb + qc*qd);
    vz = qa*qa - qb*qb - qc*qc + qd*qd;

    // 3. 叉积误差 = 测量 × 估计
    ex = ay*vz - az*vy;
    ey = az*vx - ax*vz;
    ez = ax*vy - ay*vx;

    // 4. PI补偿: Ki积分跟踪陀螺仪零偏, Kp快速收敛
    integral[0] += Ki * ex * dt;  gx += Kp*ex + integral[0];
    integral[1] += Ki * ey * dt;  gy += Kp*ey + integral[1];
    integral[2] += Ki * ez * dt;  gz += Kp*ez + integral[2];

    // 5. 四元数积分 (修正后的角速度)
    f->q[0] += 0.5 * (-qb*gx_rad - qc*gy_rad - qd*gz_rad) * dt;
    f->q[1] += 0.5 * ( qa*gx_rad + qd*gz_rad - qc*gy_rad) * dt;
    f->q[2] += 0.5 * ( qa*gy_rad - qb*gz_rad + qd*gx_rad) * dt;
    f->q[3] += 0.5 * ( qa*gz_rad + qb*gy_rad - qc*gx_rad) * dt;

    // 6. 归一化四元数
    norm = sqrt(q0^2 + q1^2 + q2^2 + q3^2);
    q0/=norm; q1/=norm; q2/=norm; q3/=norm;
}
```

### 5.3 滤波器参数

- **Kp = 0.5**：比例增益，控制加速度计对陀螺仪的修正速度（收敛速率）
- **Ki = 0.05**：积分增益，用于跟踪并补偿陀螺仪零偏（gyro bias）
- **采样周期 = 10ms**：与PID控制周期一致

### 5.4 从四元数提取欧拉角

```c
void Mahony_GetEuler(const Mahony_t *f, float *roll, float *pitch, float *yaw)
{
    *roll  = atan2f(2*(qw*qx + qy*qz), 1 - 2*(qx*qx + qy*qy)) * RAD_TO_DEG;
    *pitch = asinf(2*(qw*qy - qz*qx)) * RAD_TO_DEG;
    *yaw   = atan2f(2*(qw*qz + qx*qy), 1 - 2*(qy*qy + qz*qz)) * RAD_TO_DEG;
}
```

### 5.5 重要理解

- **加速度计为什么不能单独确定偏航**：加速度计测量的是重力向量，只能给出roll和pitch（与重力方向的夹角）。z轴旋转不会改变重力向量方向，因此无法感知yaw。确定yaw需要磁力计（地磁参考）。
- **为什么四元数优于欧拉角**：欧拉角有万向锁问题（pitch=±90°时丢失一个自由度），且涉及大量三角函数运算。四元数只有4个参数，无奇点，插值平滑。
- **Mahony vs 互补滤波**：传统互补滤波是线性一阶（高通陀螺仪 + 低通加速度计），Mahony是在SO(3)上的非线性PI补偿器，能主动估计陀螺仪偏置。

---

## 六、PID控制器

### 6.1 位置式PID

```c
float PID_Positional(PID_t *p, float target, float actual)
{
    float error = target - actual;

    // 死区
    if (p->deadband > 0 && fabsf(error) < p->deadband) error = 0;

    // 积分+抗饱和钳位
    p->integral += error;
    if (p->integral >  p->integral_limit) p->integral =  p->integral_limit;
    if (p->integral < -p->integral_limit) p->integral = -p->integral_limit;

    // 微分写在测量值上 (避免微分冲击)
    float derivative = -(actual - p->last_error);

    p->output = p->Kp * error + p->Ki * p->integral + p->Kd * derivative;

    // 输出饱和
    if (p->output >  p->output_limit) p->output =  p->output_limit;
    if (p->output < -p->output_limit) p->output = -p->output_limit;

    p->last_error = actual;
    return p->output;
}
```

### 6.2 增量式PID

```c
float PID_Incremental(PID_t *p, float target, float actual)
{
    float error = target - actual;
    // Δu = Kp*(e1-e2) + Ki*e1 + Kd*(e1-2*e2+e3)
    float delta = p->Kp * (error - p->last_err_1)
                + p->Ki * error
                + p->Kd * (error - 2*p->last_err_1 + p->last_err_2);
    p->last_err_2 = p->last_err_1;
    p->last_err_1 = error;
    return delta;
}
```

### 6.3 串级PID

```c
float PID_Cascade_Calc(PID_Cascade_t *c,
                       float outer_target, float outer_fb,
                       float inner_fb)
{
    // 外环: 角度 → 目标角速度 (输出作为内环设定值)
    c->inner_target = PID_Positional(&c->outer, outer_target, outer_fb);
    // 内环: 角速度 → 差速PWM
    c->output = PID_Positional(&c->inner, c->inner_target, inner_fb);
    return c->output;
}
```

### 6.4 技术要点

**为什么微分写在测量值上（微分先行）？**

```c
// 传统: derivative = error - last_error  (有问题)
// 改进: derivative = -(actual - last_error)  (微分先行)
```

设定值突变时（如目标速度从0跳到100），传统微分项瞬间输出极大值，引起"微分冲击"。将对误差微分改为对测量值微分，避免这个问题，因为测量值是连续变化的。

**积分饱和（Integral Windup）：**

当执行器达到物理极限（如PWM饱和到5000），误差持续存在但控制量不再增加。此时积分项还在累积，等到误差反向时，积分需要很长时间"退饱和"，导致大幅超调。

解决方案：
1. **积分钳位**：限制积分项最大值（`integral_limit = 300`）
2. **条件积分**：输出饱和时停止积分（本项目未实现，可作为改进方向）

**死区（Deadband）：**

当误差小于死区阈值（速度环 0.5cm/s）时认为已到位，将误差置零。防止目标值附近频繁调整导致电机抖动和功率浪费。

---

## 七、IAP Bootloader

### 7.1 Flash分区

| 分区 | 地址范围 | 大小 | 内容 |
|------|---------|------|------|
| **Boot区** | 0x08000000 - 0x08007FFF | 32KB | Bootloader 固件 |
| **App区** | 0x08008000 - 0x08087FFF | 512KB | 用户应用程序 |
| **备份区** | 0x08088000 - 0x080A7FFF | 128KB | 升级暂存 + 回滚备份 |

> **注意**：STM32F103ZET6 实际Flash为512KB（0x08000000 - 0x0807FFFF），分区中的App区（512KB）+ Boot区（32KB）已超出芯片容量。实际可行方案是压缩App区到约480KB，或使用更大Flash型号。另一种方案是将备份区放在外部SPI Flash。

### 7.2 升级标志

```c
#define UPGRADE_FLAG_ADDR   (ADDR_BACKUP + SIZE_BACKUP - 4)  // 0x080A7FFC
#define UPGRADE_FLAG_MAGIC  0xA5A55A5A
```

App运行中收到远程升级指令时，在备份区尾部写入magic，然后软复位。Bootloader启动时检测到该标志即进入升级模式。

### 7.3 跳转App

```c
static void JumpToApp(void)
{
    __disable_irq();                          // 1. 关中断 —— 防止跳转途中中断跑飞
    SCB->VTOR = ADDR_APP;                    // 2. 重映射中断向量表
    uint32_t sp = *(volatile uint32_t *)ADDR_APP;       // 3. 取App栈顶地址
    uint32_t pc = *(volatile uint32_t *)(ADDR_APP + 4); // 4. 取App复位地址
    __set_MSP(sp);                            // 5. 设置主栈指针
    ((void (*)(void))pc)();                   // 6. 跳转 (不复位外设)
}
```

**为什么关中断？** 跳转后App的中断向量表尚未生效。如果此时产生中断，CPU去VTOR找向量——但VTOR还没改——会跳到Bootloader的ISR，造成跑飞。

**中断向量表偏移原理：** 默认 `VTOR = 0x08000000`，中断到来时 CPU 从 `0x08000000 + 4*IRQn` 取向量。改为 `VTOR = 0x08008000` 后，从 App 的中断向量表取向量。因此 App 工程中需要在 `system_stm32f1xx.c` 中通过编译宏区分：

```c
#if defined(BUILD_BOOTLOADER)
    SCB->VTOR = FLASH_BASE;               // 0x08000000
#else
    SCB->VTOR = FLASH_BASE | 0x8000;       // 0x08008000
#endif
```

### 7.4 应用有效性检查

```c
static int IsAppValid(void)
{
    uint32_t sp = *(volatile uint32_t *)ADDR_APP;
    return (sp >= 0x20000000 && sp < 0x20010000) ? 1 : 0;
    // 栈顶指针在SRAM范围内(64KB = 0x20000000-0x2000FFFF) → 认为有效
}
```

这是一种轻量级检查方式，更可靠的做法可以加上CRC32校验整个App区。

### 7.5 YModem协议

| 特性 | 说明 |
|------|------|
| **帧格式** | SOH(128B) / STX(1K) + 序号 + ~序号 + 数据 + CRC16 |
| **起始包** | 文件名和大小（Packet 0），用于校验 |
| **CRC** | CRC16-CCITT (多项式 0x1021) |
| **重传** | NAK触发重传，最多5次 |
| **超时** | 1000ms 无响应判超时 |
| **结束** | EOT → ACK（YModem约定发两次EOT） |
| **取消** | CAN × 2 |

协议状态机（接收方）：

```
发送 'C' (请求CRC模式)
  ↓
收到 SOH[0][~0][文件名]CRC16  → ACK (包0 = 文件信息)
  ↓
收到 STX[1][~1][1024B]CRC16   → ACK + 写Flash (数据包)
  ↓
...循环...
  ↓
收到 EOT → ACK → 等待第二个EOT → ACK → 完成
```

### 7.6 双通道升级

Bootloader同时监听两路UART：

- **USB-TTL (USART3)**：115200bps，有线连接，速度快
- **HC-06蓝牙 (USART2)**：9600bps，无线升级

通道选择策略：

```c
// 1. 先尝试顺序探测
for (int ch = 0; ch < UART_CH_COUNT; ch++) {
    if (channels[ch].recv(&probe, 500) == 0) {
        active = &channels[ch];
        break;
    }
}
// 2. 都没响应 → 轮询模式 (round-robin, 10s超时)
while (HAL_GetTick() - start < 10000) {
    for (int ch = 0; ch < UART_CH_COUNT; ch++) {
        if (channels[ch].recv(&dummy, 50) == 0) {
            active = &channels[ch];
            break;
        }
    }
}
```

核心思路：两个通道都发 'C' 请求，哪个先回包就用哪个，实现"先到先得"。

### 7.7 回滚保护机制

```
升级流程:
1. Flash_BackupApp()     → App → 备份区 (保存旧固件)
2. Flash_EraseApp()      → 擦除App区
3. YModem_Receive()      → 接收新固件 → 写入App区
4. CRC32校验             → 验证完整性
5. 成功 → JumpToApp()    → 跳转
6. 失败 → Flash_RestoreBackup() → 备份区恢复旧固件
```

```c
if (YModem_Receive(&ym, &total) == 0) {
    // 升级成功
    JumpToApp();
} else {
    // 升级失败 → 回滚
    Flash_RestoreBackup();
}
```

### 7.8 HC-06 AT透传模式

按住 KEY1 上电进入 AT 命令透传模式，USB 串口和蓝牙之间建立双向转发通道：

```
PC串口终端 (USART1) ←→ Bootloader (转发) ←→ HC-06 (USART2)
```

常用AT命令：

| 命令 | 示例 | 效果 |
|------|------|------|
| `AT` | AT | 测试连接，返回OK |
| `AT+NAME` | AT+NAMESmartCar | 改蓝牙名称为 SmartCar |
| `AT+PIN` | AT+PIN8888 | 改配对码为 8888 |
| `AT+BAUD` | AT+BAUD8 | 改波特率(8=115200) |

### 7.9 固件头格式

`Bootloader_Toolchain` 定义了固件头结构（32字节）：

```c
typedef struct {
    uint32_t magic;         // 魔数: 0xA5A5A5A5
    uint32_t version;       // 版本号 (递增)
    uint32_t size;          // 固件大小
    uint32_t crc32;         // 固件CRC32校验
    uint32_t encrypt_type;  // 加密类型: 0=无, 1=XOR
    uint8_t  reserved[8];   // 保留
} FW_Header;
```

### 7.10 XOR加密

对于需要混淆的固件，使用按位XOR + 偏移混淆：

```c
// 加密: data[i] ^= (key + (start_offset + i)) & 0xFF
for (uint32_t i = 0; i < len; i++) {
    data[i] ^= (uint8_t)(encrypt_key + (offset + i));
}
```

加密映射到每个字节，密钥是随机的起始值，偏移量确保不同固件版本的混淆模式不同。

---

## 八、IIC通信

### 8.1 软件Bit-Bang实现

使用PB6(SCL)和PB7(SDA)，寄存器级GPIO操作，开漏输出：

```c
#define SCL_HIGH()  GPIOB->BSRR = (1 << 6)    // BSRR写1置位
#define SCL_LOW()   GPIOB->BSRR = (1 << (6+16)) // BSRR高16位复位
#define SDA_HIGH()  GPIOB->BSRR = (1 << 7)
#define SDA_LOW()   GPIOB->BSRR = (1 << (7+16))
#define SDA_READ()  ((GPIOB->IDR >> 7) & 1)   // IDR读取电平

#define IIC_DELAY() { for (volatile int _d = 0; _d < 50; _d++); }
```

**定时分析**：72MHz下50个空循环约4.2µs，SCL高低电平各~5µs → 周期约10µs → 频率 ~100kHz。

### 8.2 配置为开漏输出

```c
GPIOB->CRL &= ~(GPIO_CRL_CNF6 | GPIO_CRL_MODE6 | GPIO_CRL_CNF7 | GPIO_CRL_MODE7);
GPIOB->CRL |= (GPIO_CRL_CNF6_0 | GPIO_CRL_MODE6_1) |   // CNF=01(开漏), MODE=10(2MHz)
              (GPIO_CRL_CNF7_0 | GPIO_CRL_MODE7_1);
```

**为什么用开漏输出？**
1. **多设备共享总线**：多个IIC设备可以挂在同一条SDA/SCL线上
2. **线-AND仲裁**：多个主机可以同时驱动总线不会短路
3. **双向通信**：SDA既是输出也是输入（通过读IDR寄存器），开漏模式下可以安全切换方向
4. **电平兼容**：通过上拉电阻可以适配不同电压（3.3V或5V）

### 8.3 IIC时序

```
起始条件: SDA↓ 然后 SCL↓
发送字节: MSB first, 时钟由SCL控制
应答: 发送方释放SDA, 接收方拉低SDA作为ACK
停止条件: SCL↑ 然后 SDA↑
```

```c
// 写寄存器: 起始 → 设备地址+W → ACK → 寄存器地址 → ACK → 数据 → ACK → 停止
int IIC_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t data)
{
    iic_start();
    iic_send_byte(dev_addr << 1);  // 写方向
    if (iic_wait_ack()) goto err;
    iic_send_byte(reg);
    if (iic_wait_ack()) goto err;
    iic_send_byte(data);
    if (iic_wait_ack()) goto err;
    iic_stop();
    return 0;
err:
    iic_stop();
    return -1;
}
```

### 8.4 重复起始条件（Repeated Start）

读多字节时使用重复起始，不需要先发停止再重新开始：

```c
// 读多字节: 起始 → 地址+W → ACK → 寄存器 → ACK → 重复起始 → 地址+R → ACK → 读N字节 → NACK → 停止
int IIC_ReadRegs(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    iic_start();
    iic_send_byte(dev_addr << 1);          // 写地址
    if (iic_wait_ack()) goto err;
    iic_send_byte(reg);                     // 寄存器地址
    if (iic_wait_ack()) goto err;

    iic_start();                             // 重复起始!
    iic_send_byte((dev_addr << 1) | 1);      // 读地址
    if (iic_wait_ack()) goto err;

    for (uint16_t i = 0; i < len; i++) {
        buf[i] = iic_read_byte();
        if (i == len - 1) iic_nack(); else iic_ack();  // 最后一字节发送NACK
    }
    iic_stop();
    return 0;
}
```

### 8.5 软件IIC vs 硬件IIC

| 对比 | 软件IIC | 硬件IIC |
|------|---------|---------|
| 引脚 | 任意GPIO，灵活 | 固定引脚 |
| CPU占用 | 高（忙等延时） | 低（DMA可用） |
| 速率 | ~100kHz（受延时代码限制） | 最高400kHz（Fast Mode） |
| 调试 | 容易（每步可控） | 复杂（状态机，需查SR） |
| 代码量 | 小，无依赖 | 依赖HAL库 |

本项目选择软件IIC主要是：引脚灵活（PB6/PB7），MPU6050和OLED共用一条总线，且项目对CPU占用不敏感。

---

## 九、MPU6050 IMU

### 9.1 初始化流程

```c
int MPU6050_Init(void)
{
    uint8_t whoami = 0;
    IIC_ReadReg(MPU6050_ADDR, MPU6050_RA_WHO_AM_I, &whoami);
    if (whoami != 0x68) return -1;   // 器件ID验证

    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_PWR_MGMT_1, 0x00);  // 唤醒(清sleep位)
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_GYRO_CONFIG, 0x18);  // 陀螺仪 ±2000°/s
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_ACCEL_CONFIG, 0x18); // 加速度 ±16g
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_SMPLRT_DIV, 0x07);   // 采样率 1kHz/(7+1)=125Hz
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_CONFIG, 0x06);       // DLPF 42Hz
    return 0;
}
```

### 9.2 关键寄存器

| 寄存器 | 地址 | 值 | 含义 |
|--------|:----:|:---:|------|
| WHO_AM_I | 0x75 | 0x68 | 器件ID |
| PWR_MGMT_1 | 0x6B | 0x00 | 唤醒，选择内部振荡器 |
| GYRO_CONFIG | 0x1B | 0x18 | ±2000°/s, 灵敏度 16.4 LSB/°/s |
| ACCEL_CONFIG | 0x1C | 0x18 | ±16g, 灵敏度 2048 LSB/g |
| SMPLRT_DIV | 0x19 | 0x07 | 分频系数7, 输出速率 1kHz/8=125Hz |
| CONFIG (DLPF) | 0x1A | 0x06 | DLPF 42Hz 截止频率 |
| ACCEL_XOUT_H | 0x3B | - | 加速度计数据起始 |
| GYRO_XOUT_H | 0x43 | - | 陀螺仪数据起始 |

### 9.3 数字低通滤波器（DLPF）

MPU6050内置可配置数字低通滤波器，寄存器 CONFIG (0x1A) 的 [2:0] 位控制：

| DLPF_CFG | 加速度计带宽 | 陀螺仪带宽 | 延迟 |
|:---------:|:----------:|:----------:|:----:|
| 0 | 260Hz | 256Hz | 0.5ms |
| 4 | 20Hz | 20Hz | 10ms |
| 5 | 10Hz | 10Hz | 13ms |
| **6** | **5Hz** | **5Hz** | **19ms** |

本项目设置 DLPF_CFG=6（42Hz 带宽），平衡噪声抑制和响应延迟。

### 9.4 数据读取

```c
// 加速度计: 一次读取6字节 (ACCEL_XOUT_H 至 ACCEL_ZOUT_L)
uint8_t buf[6];
IIC_ReadRegs(MPU6050_ADDR, 0x3B, buf, 6);
*ax = (int16_t)((buf[0] << 8) | buf[1]);  // 大端格式
*ay = (int16_t)((buf[2] << 8) | buf[3]);
*az = (int16_t)((buf[4] << 8) | buf[5]);

// 转换: 原始值 → 物理值
float ax_g = (float)*ax / 2048.0f;   // ±16g, 2048 LSB/g
float gz_dps = (float)*gz / 16.4f;   // ±2000°/s, 16.4 LSB/°/s
```

---

## 十、编码器测速

### 10.1 正交编码器原理

霍尔增量式编码器输出两路相位差90°的方波信号（通道A和通道B）：

- **正转**：A领先B 90°
- **反转**：B领先A 90°
- **四倍频（x4 decode）**：定时器同时对A和B的上升沿和下降沿计数，每圈脉冲数 = PPR × 4

STM32定时器编码器模式（`TIM_ENCODERMODE_TI12`）自动处理：

```c
void TIM_Encoder_Init(uint8_t tim, uint16_t period)
{
    case 2:
        HAL_TIM_Encoder_Init(&htim2, TIM_ENCODERMODE_TI12);  // TI1+TI2双沿
        HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
        break;
}

int16_t TIM_Encoder_Read(uint8_t tim)
{
    return (int16_t)__HAL_TIM_GET_COUNTER(&htim2);  // 直接读CNT
}

void TIM_Encoder_Reset(uint8_t tim)
{
    __HAL_TIM_SET_COUNTER(&htim2, 0);  // 清零CNT
}
```

### 10.2 RPM换算

```c
// GA37-520: 霍尔13线 × 减速比90 × 4倍频 = 4680 PPR
#define ENCODER_PPR 390  // 每转脉冲数 (已包含4倍频? 实际应确认)

// 脉冲 → cm/s (10ms周期)
static float pulse_to_speed(int16_t pulses) {
    float rpm = (float)pulses * 6000.0f / (float)ENCODER_PPR;
    return rpm * 2.0f * 3.14159f * WHEEL_RADIUS_CM / 60.0f;
}
```

注意：`ENCODER_PPR = 390` 在代码中定义为390（似乎是霍尔线数13 × 减速比90 / 3？需要确认实际值）。正确值应为：霍尔传感器线数 × 减速比 × 4（正交解码），即 13 × 90 × 4 = 4680 PPR。

### 10.3 为什么每10ms复位计数器

每次读取CNT后立即清零，避免32位计数器溢出（虽然CNT只有16位，但周期读取+复位更可靠）。读取到的值就是本次周期内的脉冲增量，不需要差分运算。

---

## 十一、项目修复记录

项目从原始竞赛代码重构过程中修复了以下关键问题：

### 修复1：IIC寄存器级GPIO配置

**问题**：原始代码使用HAL库的`HAL_GPIO_WritePin`进行IIC操作，每次调用经过多层函数封装，时序精度不可控。

**解决**：改用寄存器直接操作（BSRR/IDR/CRL），位带操作实现微秒级时序控制，实测~100kHz稳定通信。

### 修复2：Mahony四元数滤波器替代纯积分

**问题**：原始姿态解算使用 `yaw += gyro_z * dt` 纯积分，陀螺仪零偏导致角度快速漂移。

**解决**：实现完整的 Mahony AHRS 滤波器，利用加速度计修正陀螺仪漂移。Ki 积分项自动估计并补偿陀螺仪零偏误差。

### 修复3：SystemClock_Config 72MHz配置

**问题**：时钟配置不完整，系统可能运行在默认的HSI 8MHz而非目标72MHz。

**解决**：显式配置 HSE → PLL (x9) → SYSCLK = 72MHz，包括Flash等待周期(2WS)和APB1/APB2分频器。

```c
RCC->CR |= RCC_CR_HSEON;    // 使能HSE
while (!(RCC->CR & RCC_CR_HSERDY));
FLASH->ACR = FLASH_ACR_LATENCY_2;  // 72MHz需要2个等待周期
RCC->CFGR |= RCC_CFGR_PLLSRC_HSE_PREDIV | RCC_CFGR_PLLMULL9;  // 8MHz×9=72MHz
RCC->CR |= RCC_CR_PLLON;
while (!(RCC->CR & RCC_CR_PLLRDY));
RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;  // 切换系统时钟
```

### 修复4：电机GPIO初始化

**问题**：GPIO方向引脚（PC0-PC3）未正确初始化为推挽输出，电机控制不可靠。

**解决**：在`Motor_Init()`中补充寄存器级GPIO配置，同时使能PC4(STBY)并拉高使能TB6612。

### 修复5：Flash备份/恢复功能

**问题**：原始Bootloader缺少完整的备份和回滚机制，升级中断会导致设备变砖。

**解决**：实现`Flash_BackupApp()`（App→备份区）和`Flash_RestoreBackup()`（备份→App），在升级失败时自动恢复旧固件。

### 修复6：姿态解算重写

**问题**：原始姿态模块依赖MPU6050的DMP硬件，但DMP固件加载不稳定，FIFO读取时序苛刻。

**解决**：改为纯软件 Mahony 滤波，不依赖DMP。使用原始加速度和陀螺仪数据，在MCU上完成四元数解算。

### 修复7：系统时钟配置

**问题**：SystemInit中VTOR设置，Bootloader和App通过宏区分，但共享system_stm32f1xx.c时容易冲突。

**解决**：通过编译器宏 `BUILD_BOOTLOADER` 区分VTOR基址：

```c
#if defined(BUILD_BOOTLOADER)
    SCB->VTOR = FLASH_BASE;
#else
    SCB->VTOR = FLASH_BASE | 0x8000;
#endif
```

---

## 十二、面试高频问题

### 基础嵌入式

#### 1. STM32F103启动流程是怎样的？

上电后CPU从0x00000000取栈顶指针（MSP），从0x00000004取复位向量（PC），跳转到`SystemInit`（配置时钟、VTOR），然后跳转到`main`。这是由于STM32通过Boot引脚映射将Flash（0x08000000）映射到0x00000000。启动文件`startup_stm32f103xe.s`中定义了中断向量表，`Reset_Handler`先调用`SystemInit`再调用`main`。

#### 2. 中断和异常的区别？

异常是内核内部事件：复位、NMI、HardFault、SysTick等。中断是外设事件：USART、TIM、EXTI等。在NVIC中，异常有固定优先级，中断优先级可编程。两者都通过向量表查找ISR入口。

#### 3. volatile关键字的作用？

告诉编译器不要优化该变量，每次读写必须从内存地址访问而非寄存器缓存。用于：硬件寄存器（如 `GPIOB->IDR`）、中断和主循环共享的变量（如 `sys_tick`）。缺少volatile可能导致编译器优化掉看似"无用"的循环读取，或读到的值不是最新值。

#### 4. sizeof(struct)如何计算？

涉及对齐和填充。结构体成员的偏移量必须是其对齐大小的整数倍，结构体总大小必须是最大成员对齐大小的整数倍。例如包含uint8_t、uint32_t、uint16_t的结构体，实际大小可能是12字节而非7字节。可以使用 `__attribute__((packed))` 或 `#pragma pack(1)` 取消对齐，但访问速度会降低。固件头结构体`FW_Header`应packed以防止解析错误。

#### 5. static关键字的作用？

- **修饰局部变量**：保持变量值在函数调用间不变，存储在静态区而非栈
- **修饰全局变量/函数**：限制作用域到当前文件（内部链接属性），防止命名冲突
- 在PID结构体中，积分项`integral`是连续调用间需要保持的状态，适合用static封装在模块内部

### 控制系统

#### 6. PID参数整定方法？

本项目的整定流程：
1. **先调速度环**：Ki和Kd设为0，增大Kp直到临界振荡，记录振荡周期Tu和临界增益Ku
2. **Ziegler-Nichols法**：Ku=4.0, Tu=0.2s → Kp=0.6×Ku=2.4, Ki=1.2×Ku/Tu, Kd=3×Ku×Tu/40
3. **手动微调**：增加Kd抑制超调（本项目Kd=0.08），加入Ki消除静差（Ki=0.15）
4. **再调方向环**：外环Kp=8.0（先响应），内环Kp=3.5（快速抑制扰动）
5. **注意**：Z-N法只给初始值，实际需根据赛道表现微调

#### 7. 串级PID相比单环PID的优点？

**本质区别**：串级PID在内环引入了一个额外的反馈量（角速度），这个量比外环的反馈量（角度）变化更快。

- 内环先抑制角速度扰动（如路面不平、单轮压到障碍物），这些扰动在角度上体现之前就被抑制了
- 外环（角度）对低频偏差进行校正，时间常数可以更大
- 类比：内环是"快速反应部队"，外环是"精确瞄准"

如果不串级，角度PID需要等偏差累积到一定程度才开始纠正，响应滞后，车体会明显晃动。

#### 8. 增量式PID和位置式PID的区别？

| 对比 | 增量式 | 位置式 |
|------|--------|--------|
| 输出 | Δu（增量） | u（全量） |
| 积分 | 隐含在误差累加中 | 显式积分项 |
| 误动作 | 小（只输出变化量） | 大（全量突变） |
| 积分饱和 | 天然不饱和 | 需要anti-windup |
| 适用场景 | 执行器有保持特性（步进电机） | 执行器无积分特性（PWM占空比） |

本项目速度环和方向环都使用位置式PID，因为PWM没有"记忆"特性，需要位置式输出绝对占空比值。

#### 9. 如何防止积分饱和（Anti-windup）？

本项目采用**积分钳位**法：

```c
p->integral += error;
if (p->integral >  p->integral_limit) p->integral =  p->integral_limit;
if (p->integral < -p->integral_limit) p->integral = -p->integral_limit;
```

更高级的方法：
- **条件积分法**：输出饱和时停止积分累加
- **积分分离法**：误差大时Ki=0，误差小时才积分
- **跟踪反绕法**：输出饱和时将误差反馈到积分项

#### 10. 死区（Deadband）的作用是什么？

防止目标值附近频繁切换导致电机抖动和齿轮磨损。当误差小于阈值时认为已到位，误差强制设零。速度环死区设为0.5cm/s，方向环未设死区（角度控制需要更灵敏）。

### 姿态/Mahony

#### 11. 为什么四元数优于欧拉角？

欧拉角有两个核心问题：一是**万向锁**（pitch=±90°时roll和yaw退化到同一自由度，失去一个控制维度）；二是**计算复杂度**（涉及大量三角函数）。四元数只有4个参数（qw, qx, qy, qz），无奇点，插值平滑（球面线性插值），计算量小（只有乘加运算）。从四元数到欧拉角的转换只需在输出阶段做一次atan2/asin。

#### 12. Mahony滤波和互补滤波的区别？

传统互补滤波是**线性一阶**：高通(陀螺仪) + 低通(加速度计)，固定截止频率。Mahony是在SO(3)上的**非线性PI补偿器**，比例项(Kp)控制收敛速度，积分项(Ki)主动估计并补偿陀螺仪零偏。Mahony本质上更优雅——它处理的是旋转矩阵上的误差，而不是标量角度误差。

#### 13. 加速度计为什么不能单独确定偏航（yaw）？

加速度计测量的是重力向量（静止时），这个向量只能给出与重力垂直的两个轴（roll和pitch）的信息。绕重力方向（z轴）旋转，加速度计读数不变——因为重力方向不变。确定yaw需要磁场参考（磁力计），本项目不涉及磁力计，因此yaw仍然会缓慢漂移。

#### 14. 陀螺仪漂移怎么补偿？

Mahony滤波器通过积分项自动补偿：

1. 加速度计测量"真实"重力方向
2. 四元数估计"预测"的重力方向
3. 两者的叉积是误差信号
4. 误差经PI控制器修正陀螺仪读数
5. **积分项 (Ki)** 累积误差 → 成为陀螺仪零偏的估计值
6. 修正后的陀螺仪参与四元数积分

Ki=0.05，采样周期10ms，每次Ki×error×dt ≈ 很小但持续累积，最终稳定在陀螺仪的真实零偏附近。

### Bootloader

#### 15. IAP和ICP的区别？

- **ICP (In-Circuit Programming)**：通过JTAG/SWD外部编程器烧写，需要专用硬件（如ST-Link），适合工厂烧录和开发调试
- **IAP (In-Application Programming)**：应用程序运行时擦写自身Flash的某个区域，通过UART/蓝牙/USB等通信接口接收新固件，无需外部编程器，适合现场升级

本项目Bootloader实现IAP，用户可以通过USB-TTL或蓝牙手机APP发送固件完成升级。

#### 16. YModem相比XModem的优点？

YModem是XModem的改进版本：
- **更大数据包**：支持1KB（STX模式），XModem只有128字节，吞吐量提升8倍
- **文件名和大小**：Packet 0 传输文件名和文件大小，接收方可做校验和进度显示
- **批处理**：YModem可以连续传输多个文件（本项目只传一个）
- **向后兼容**：YModem接收方也能处理XModem的SOH包

#### 17. 如何确保升级安全？

四层安全保障：
1. **CRC32校验**：固件完整写入后对整个App区做CRC32，与固件头中的CRC32比对
2. **版本检查**：新固件版本必须 >= 当前版本（防止误刷旧固件导致回退）
3. **回滚机制**：升级前先备份当前App；升级失败自动恢复
4. **加密传输**：XOR加偏移混淆，防止固件被截获后直接使用

#### 18. Flash写入需要注意什么？

- **必须先擦除后写入**：Flash只能将1写为0，不能将0写为1。擦除操作将整页置为0xFF
- **页对齐**：擦除以页为单位（STM32F103为1KB/2KB），写入地址必须对齐到写入粒度
- **忙等待**：每次写入/擦除后检查FLASH_SR的BSY位
- **解锁序列**：写FLASH_KEYR = 0x45670123 → 0xCDEF89AB
- **写入期间禁止读Flash**：CPU执行代码在Flash中时写入同一Flash会死机——因此Bootloader的写入代码要确保运行在RAM或不同扇区

#### 19. Flash分区的大小问题？

**注意**：STM32F103ZET6实际Flash为512KB（0x08000000 - 0x0807FFFF），而分区表定义App区为512KB + Boot区32KB，超出芯片容量。这是因为项目参考了更大Flash型号的STM32F103ZE（部分型号有1MB版本）。在实际部署中，需要调整分区：
- 方案1：App区压缩至480KB（0x08008000 - 0x0807FFFF）
- 方案2：使用外部SPI Flash存储备份区
- 方案3：使用1MB Flash型号（需要验证兼容性）

#### 20. 双通道升级方案的设计思路？

设计目标是让用户可以通过有线(USB-TTL)或无线(蓝牙)两种方式升级固件，系统自动选择最先响应的通道：

```
Upgrade Mode Entry
  → 初始化两路UART
  → 在两个通道上都发'C'(YModem请求)
  → 轮询两路UART (round-robin, 50ms超时轮换)
  → 第一个收到字节的通道 = active
  → 后续所有YModem通信都用active通道
  → 10秒无响应 → 超时退出
```

有了蓝牙通道，调试时不需要每次插线，手机APP（如Serial Bluetooth Terminal）就能完成固件升级。

### IIC

#### 21. IIC起始条件和停止条件的时序？

- **起始条件 (Start)**：SCL高电平时，SDA从高到低跳变
- **停止条件 (Stop)**：SCL高电平时，SDA从低到高跳变

```c
static void iic_start(void) {
    SDA_HIGH(); delay();
    SCL_HIGH(); delay();  // SCL高时SDA↓
    SDA_LOW();  delay();
    SCL_LOW();  delay();
}

static void iic_stop(void) {
    SDA_LOW();  delay();
    SCL_HIGH(); delay();  // SCL高时SDA↑
    SDA_HIGH(); delay();
}
```

#### 22. 为什么IIC要用开漏输出？

SDA和SCL配置为开漏输出（CRL寄存器CNF=01）+ 外部上拉电阻：

- 多个设备可以同时连接在总线上，任意设备可以拉低总线（线-AND）
- 总线仲裁时，主动拉低的设备赢得仲裁（先检测到SDA被拉低即退让）
- 开漏模式下，输出"1"时引脚为高阻态，此时可以读取IDR寄存器实现双向通信
- 不会发生推挽输出中两个设备一个输出高一个输出低导致的短路

#### 23. 软件IIC vs 硬件IIC的优缺点？

项目中因为需要连接两个IIC设备（MPU6050 + OLED），共用一个总线。如果用硬件IIC需要确认引脚是否被其他外设占用。软件IIC灵活性更高，调试时可以用逻辑分析仪抓取每一步时序，发现问题更直观。缺点是延时循环占用CPU，不能做其他事。

### 系统

#### 24. HSE 8MHz如何得到72MHz系统时钟？

```c
// 1. 使能HSE (8MHz外部晶振)
RCC->CR |= RCC_CR_HSEON;
while (!(RCC->CR & RCC_CR_HSERDY));

// 2. 配置Flash等待周期 (72MHz需要2个等待状态)
FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

// 3. 配置PLL: HSE × 9 = 72MHz
RCC->CFGR |= RCC_CFGR_PLLSRC_HSE_PREDIV | RCC_CFGR_PLLMULL9;

// 4. 使能PLL并等待锁定
RCC->CR |= RCC_CR_PLLON;
while (!(RCC->CR & RCC_CR_PLLRDY));

// 5. 切换系统时钟到PLL输出
RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

// 6. 配置APB分频: APB1=36MHz, APB2=72MHz
RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;  // APB2 = SYSCLK/1
RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;  // APB1 = SYSCLK/2
```

#### 25. 为什么不用FreeRTOS？

这是一个关于RTOS vs 裸机的前端问题。回答要点：项目需求简单，控制任务固定，没有复杂的同步/通信需求。时间片轮询已满足需求且更轻量。但如果系统扩展（加入WiFi模块、传感器融合算法、多级任务优先级），RTOS的优势会显现。

#### 26. SysTick的作用？

SysTick是Cortex-M3内核自带的24位递减计时器，通常配置为1ms中断。本项目用它：
- 驱动 `HAL_IncTick()`（HAL库的时基）
- 驱动 `sys_tick++`（主循环 `millis()` 读取）
- 不直接参与PWM或编码器（这些由TIM1/TIM2/TIM3硬件完成）

#### 27. 中断优先级怎么配置？

STM32F103使用NVIC，支持16级抢占优先级（4位优先级，无子优先级分组）。分组规则由`NVIC_SetPriorityGrouping`或`HAL_NVIC_SetPriorityGrouping`设置。项目中SysTick优先级设为最低，确保外设中断（如UART接收）不被SysTick阻塞。

### 项目综合

#### 28. 这个项目的最大挑战是什么？

姿态解算的漂移问题。最初用MPU6050的DMP硬解，看似方便但实际使用中DMP初始化时序很苛刻，FIFO读取稍有不慎就会损坏数据，而且DMP固件加载需要从寄存器逐个写入几百字节，不稳定。后来决定全部用软件解算——自己实现Mahony滤波器。这需要对四元数、SO(3)群、PI补偿器有深入理解。实现后发现效果比DMP还稳定，而且完全可控，调试时每步都能log。

#### 29. 如何调试PID参数？

1. **串口打印**：通过USART1打印速度、角度、PWM值，用串口助手或Python画实时曲线
2. **OLED实时显示**：车跑起来时直接看屏幕上的数据
3. **逻辑分析仪抓PWM**：查看PWM占空比变化，判断控制器的响应速度和稳定性
4. **试凑法**：从纯P开始，Kp小步增加直到临界振荡，记录Ku和Tu，代入Z-N公式得到初始值
5. **微调**：根据实际赛道表现微调——直线加速是否抖动、转弯是否灵敏

#### 30. 时间片轮询和RTOS各自的优缺点？

**时间片轮询**：
- 优点：实现简单，无内核开销，行为完全确定，无调度抖动
- 缺点：任务耦合度高（一个任务跑太久会影响其他任务），优先级无法动态调整

**RTOS**：
- 优点：任务独立开发，优先级抢占，通信同步机制完善，代码可维护性高
- 缺点：内核开销（上下文切换、栈空间），调度不确定性（优先级反转），入门门槛高

#### 31. HC-06蓝牙模块的工作原理？

HC-06是从机模块（只能被连接），工作在蓝牙2.0 SPP（Serial Port Profile）模式。配对后建立虚拟串口连接，手机或PC通过蓝牙向HC-06发送数据，HC-06通过UART转发给STM32；STM32通过UART发给HC-06的数据同样透传到手机。HC-06出厂默认波特率9600，名称"HC-06"，配对码1234。通过AT命令（按住KEY1进入透传模式）可以修改这些参数。

---

> 本文档基于 `SmartCar_Control` 和 `Bootloader_Toolchain` 两个项目的实际代码编写。
> 
> 保存时间：2026-05-28
> 
> 目标受众：嵌入式软件工程师（1-3年经验）面试准备
