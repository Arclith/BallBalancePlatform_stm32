import serial
import struct
import time
import matplotlib
matplotlib.use('TkAgg')  # 强制使用交互式后端
import matplotlib.pyplot as plt
import numpy as np
import mplcursors
from scipy.fft import fft, fftfreq
from scipy.signal import butter, filtfilt

# --- 配置参数 ---
SERIAL_PORT = 'COM3'  # 请根据实际情况修改
BAUD_RATE = 115200
RECORD_TIME = 10      # 采集时长（秒）
ENABLE_FILTER = True  # 是否开启软件滤波
CUTOFF_FREQ = 10.0     # 截止频率 (Hz)，只保留 5Hz 以下的信号
FFT_POINTS = 512     # FFT 补零点数，建议设为 2 的幂次 (如 1024, 2048)
# ----------------

def lowpass_filter(data, cutoff, fs, order=5):
    nyq = 0.5 * fs
    normal_cutoff = cutoff / nyq
    b, a = butter(order, normal_cutoff, btype='low', analog=False)
    y = filtfilt(b, a, data)
    return y

def collect_data():
    data_list = []
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.1)
        ser.reset_input_buffer()
        print(f"开始采集数据...")
        start_time = time.time()
        
        buffer = b""
        while (time.time() - start_time) < RECORD_TIME:
            # 批量读取缓冲区所有数据
            if ser.in_waiting > 0:
                buffer += ser.read(ser.in_waiting)
            
            # 处理缓冲区中的完整帧
            while len(buffer) >= 8: # 3字节头 + 4字节数据 + 1字节校验
                idx = buffer.find(b'\xAA\xBB\xCC')
                if idx == -1:
                    buffer = buffer[-2:] # 没找到头，保留最后两个字节防止头被切断
                    break
                if idx + 8 <= len(buffer):
                    frame = buffer[idx:idx+8]
                    data_bytes = frame[3:7]
                    checksum = frame[7]
                    if (sum(data_bytes) & 0xFF) == checksum:
                        val = struct.unpack('<f', data_bytes)[0]
                        data_list.append(val)
                        buffer = buffer[idx+8:] # 移除已处理帧
                    else:
                        buffer = buffer[idx+1:] # 校验失败，跳过当前头
                else:
                    break # 数据不足一帧，等待下次读取
        
        ser.close()
        print(f"采集完成，共获取 {len(data_list)} 个点。")
        return np.array(data_list)
    
    except Exception as e:
        print(f"错误: {e}")
        return None

def analyze_data(data):
    if len(data) < 10:
        print("采集到的有效数据点太少。")
        return

    # 1. 计算实际采样频率
    fs = len(data) / RECORD_TIME
    print(f"估算实际采样频率: {fs:.2f} Hz")
    
    # 打印前几个数据点进行调试
    print("前5个数据点:", data[:5])

    # 时间轴
    t = np.arange(len(data)) / fs

    # --- 滤波处理 ---
    if ENABLE_FILTER:
        # 截止频率不能超过采样频率的一半 (奈奎斯特频率)
        actual_cutoff = min(CUTOFF_FREQ, fs / 2 - 0.1)
        data_filtered = lowpass_filter(data, actual_cutoff, fs)
        plot_data = data_filtered
        label_suffix = f" (Filtered < {actual_cutoff}Hz)"
    else:
        plot_data = data
        label_suffix = " (Raw)"

    # 2. FFT 计算
    n = len(data)
    n_fft = FFT_POINTS  # 使用宏定义的补零点数
    window = np.hanning(n)
    xf = fftfreq(n_fft, 1/fs)[:n_fft//2]

    # 计算原始数据的 FFT
    data_raw_detrended = data - np.mean(data)
    yf_raw = fft(data_raw_detrended * window, n=n_fft)
    amplitude_raw = 2.0/n * np.abs(yf_raw[0:n_fft//2]) * 2.0

    # 如果开启了滤波，计算滤波后的 FFT
    if ENABLE_FILTER:
        data_filt_detrended = data_filtered - np.mean(data_filtered)
        yf_filt = fft(data_filt_detrended * window, n=n_fft)
        amplitude_filt = 2.0/n * np.abs(yf_filt[0:n_fft//2]) * 2.0
    
    # 3. 绘图
    plt.figure(figsize=(12, 8))

    # 时域波形
    plt.subplot(2, 1, 1)
    if ENABLE_FILTER:
        plt.plot(t, data, color='gray', alpha=0.5, label='Raw Data')
        plt.plot(t, data_filtered, color='blue', label='Filtered Data')
    else:
        plt.plot(t, data, color='blue', label='Raw Data')
    plt.title(f'Time Domain Waveform{label_suffix}')
    plt.xlabel('Time (s)')
    plt.ylabel('Acceleration (g)')
    plt.legend()
    plt.grid(True)

    # 频域波形
    plt.subplot(2, 1, 2)
    if ENABLE_FILTER:
        plt.plot(xf, amplitude_raw, color='gray', alpha=0.5, label='Raw FFT')
        plt.plot(xf, amplitude_filt, color='red', label='Filtered FFT')
        # 标注最大频率点（基于滤波后的数据）
        max_idx = np.argmax(amplitude_filt[1:]) + 1
        peak_amp = amplitude_filt[max_idx]
    else:
        plt.plot(xf, amplitude_raw, color='red', label='Raw FFT')
        max_idx = np.argmax(amplitude_raw[1:]) + 1
        peak_amp = amplitude_raw[max_idx]

    plt.title('Frequency Domain (FFT) Comparison')
    plt.xlabel('Frequency (Hz)')
    plt.ylabel('Amplitude')
    plt.legend()
    plt.grid(True)
    
    # 标注最大频率点
    if peak_amp > 0.001: 
        plt.annotate(f'Peak: {xf[max_idx]:.2f}Hz', 
                     xy=(xf[max_idx], peak_amp), 
                     xytext=(xf[max_idx]+1, peak_amp),
                     arrowprops=dict(facecolor='black', shrink=0.05))

    # 启用交互式光标
    cursor = mplcursors.cursor(hover=True)
    @cursor.connect("add")
    def _(sel):
        sel.annotation.set_text(f"X: {sel.target[0]:.2f}\nY: {sel.target[1]:.4f}")

    # --- 添加类似 MATLAB 的滚轮缩放功能 ---
    def zoom_factory(ax, base_scale=2.):
        def zoom_fun(event):
            # 获取当前坐标轴范围
            cur_xlim = ax.get_xlim()
            cur_ylim = ax.get_ylim()
            xdata = event.xdata # 鼠标当前位置
            ydata = event.ydata
            if xdata is None or ydata is None: return
            
            if event.button == 'up':
                # 放大
                scale_factor = 1 / base_scale
            elif event.button == 'down':
                # 缩小
                scale_factor = base_scale
            else:
                scale_factor = 1
            
            new_width = (cur_xlim[1] - cur_xlim[0]) * scale_factor
            new_height = (cur_ylim[1] - cur_ylim[0]) * scale_factor
            
            rel_x = (cur_xlim[1] - xdata) / (cur_xlim[1] - cur_xlim[0])
            rel_y = (cur_ylim[1] - ydata) / (cur_ylim[1] - cur_ylim[0])
            
            ax.set_xlim([xdata - new_width * (1 - rel_x), xdata + new_width * (rel_x)])
            ax.set_ylim([ydata - new_height * (1 - rel_y), ydata + new_height * (rel_y)])
            plt.draw()

        fig = ax.get_figure()
        fig.canvas.mpl_connect('scroll_event', zoom_fun)

    # 为两个子图都添加滚轮缩放
    for ax in plt.gcf().axes:
        zoom_factory(ax)

    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    print("--- 程序已启动 ---")
    # 检查是否安装了必要库
    # pip install pyserial numpy matplotlib scipy
    captured_data = collect_data()
    if captured_data is not None:
        analyze_data(captured_data)
