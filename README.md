# 串口助手（UartAssistant）使用说明

## 1. 软件简介

UartAssistant 是基于 Qt 编写的串口调试助手，面向嵌入式 / 单片机开发中的串口收发调试场景。支持串口参数配置、HEX 收发、时间戳显示、定时发送、JSON 配置文件导入等功能。

## 2. 菜单入口

| 菜单 | 功能 |
|---|---|
| 设置 → 打开设置 | 打开设置页面，调整串口与收发参数 |
| 导入配置 → 导入配置文件 | 从 JSON 文件（如 `setting.json`）导入配置 |
| 帮助 → 使用说明 | 打开本文档 |
| 帮助 → 关于 | 查看版本信息 |

## 3. 串口参数

| 参数 | 常用取值 | 说明 |
|---|---|---|
| 端口 | macOS/Linux: `/dev/tty.usbserial-*`；Windows: `COMx` | 系统识别到的串口设备 |
| 波特率 | 9600、19200、38400、57600、115200、921600 | 通信双方必须一致 |
| 数据位 | 5 / 6 / 7 / 8 | 常用 8 |
| 校验位 | None / Even / Odd / Space / Mark | 常用 None |
| 停止位 | 1 / 1.5 / 2 | 常用 1 |
| 流控制 | None / Software / Hardware | 常用 None |

最常见的组合是 **115200 8N1**：波特率 115200、8 数据位、无校验、1 停止位。

## 4. 接收区功能

- **HEX 显示**：把收到的字节按十六进制展示（如 `AA 55 0D 0A`）
- **显示时间戳**：每条数据前标注接收时刻，便于分析时序
- **自动换行**：每条数据独立成行
- **发送回显**：发送的内容同步显示在接收区，便于对照

## 5. 发送区功能

- **HEX 发送**：按十六进制字节发送（如 `AA 55 01 02`），非法字符会被忽略
- **行尾符**：CRLF(`\r\n`) / LF(`\n`) / CR(`\r`) / 无 —— 很多 AT 指令或命令行设备必须以 `\r\n` 结尾
- **定时发送**：按固定间隔自动重复发送，间隔单位毫秒

## 6. 配置文件

配置文件为 JSON 格式，项目中的 `setting.json` 是唯一的配置文件。程序启动时读取它；手动修改设置后会自动保存回同一个文件：

```json
{
  "version": 1,
  "encoding": "UTF-8",
  "serial": {
    "portName": "/dev/tty.usbserial-0001",
    "baudRate": 115200,
    "dataBits": 8,
    "parity": "None",
    "stopBits": 1,
    "flowControl": "None"
  },
  "receive": {
    "showHex": false,
    "showTimestamp": true,
    "autoWrap": true,
    "showSendEcho": true
  },
  "send": {
    "sendHex": false,
    "newline": "CRLF",
    "autoSend": false,
    "autoSendIntervalMs": 1000
  },
  "log": {
    "saveToFile": false,
    "logPath": "uart-log.txt"
  }
}
```

字段说明：

- `serial`：串口参数（端口、波特率、数据位、校验、停止位、流控）
- `receive`：接收显示选项（HEX、时间戳、自动换行、发送回显）
- `send`：发送选项（HEX、行尾符、定时发送及间隔）
- `log`：接收日志保存选项
- `encoding`：收发文本编码（UTF-8 / GBK 等）
- `version`：配置格式版本，便于后续升级

通过菜单 **导入配置 → 导入配置文件** 选择 JSON 文件后，导入内容会加载到当前设置并覆盖项目中的 `setting.json`。

## 7. 常见问题

1. **端口列表里没有我的设备**
   - 检查 USB 线是否支持数据传输（有些线仅供电）
   - 安装 USB 转串口驱动（CH340 / CP210x / PL2303 等）
   - macOS/Linux 下确认设备权限（如把用户加入 `dialout` 组）
2. **收到乱码**
   - 确认双方波特率、数据位、校验位一致
   - 切换 `encoding`（UTF-8 / GBK）
3. **提示串口被占用 / 打开失败**
   - 关闭其他占用该串口的程序（串口监视器、另一个助手实例等）
4. **发送后设备无响应**
   - 检查行尾符是否为设备要求的 `\r\n` 或 `\n`
   - HEX 发送模式下内容是否为合法十六进制

## 8. 关于

- 版本：0.1
- 构建：Qt 6 / CMake
