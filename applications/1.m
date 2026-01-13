%% 原始语音信号时域与频域绘图
close all;  % 关闭所有画布

files = {'demo1.wav', 'demo2.wav', 'demo3.wav'};

for k = 1:length(files)
    [x, Fs] = audioread(files{k}); 
    t = (0:length(x)-1)/Fs;       
    
    figure;
    subplot(2,1,1);
    plot(t, x);
    xlabel('时间 (s)');
    ylabel('幅度');
    title(['语音信号 ', num2str(k), ' 时域波形']);
    
    N = length(x);
    X = fft(x);
    half = floor(N/2);
    X_mag = abs(X(1:half+1))/N;    
    f = (0:half)*(Fs/N);           

    idx = f <= 8000;

    subplot(2,1,2);
    plot(f(idx), 2*X_mag(idx)); 
    xlabel('频率 (Hz)');
    ylabel('幅度');
    title(['语音信号 ', num2str(k), ' 单边频谱']);
end

%% 重采样到96kHz并对齐
targetFs = 96000;

signals = cell(1, length(files));
maxLen = 0;

for k = 1:length(files)
    [x, Fs] = audioread(files{k});
    x_resampled = resample(x, targetFs, Fs);
    signals{k} = x_resampled;
    maxLen = max(maxLen, length(x_resampled));
end

for k = 1:length(signals)
    lenDiff = maxLen - length(signals{k});
    if lenDiff > 0
        signals{k} = [signals{k}; zeros(lenDiff,1)];
    end
end

%% 对第一个信号设计并应用低通巴特沃斯滤波器（通带6kHz，阻带7kHz）

Fp1 = 6000;           
Fs1_stop = 7000;     
Rp1 = 1;             
Rs1 = 40;             
Fs_res = targetFs;  


Wp = Fp1/(Fs_res/2);
Ws = Fs1_stop/(Fs_res/2);
[n1,Wn1] = buttord(Wp, Ws, Rp1, Rs1);
[z1,p1,k1] = butter(n1, Wn1, 'low');
sos1 = zp2sos(z1,p1,k1);

filtered_sig1 = sosfilt(sos1, orig_sig1);
signals{1} = filtered_sig1;

%% 余弦调制，将三路信号调制到12kHz、24kHz、36kHz
Fc = [12000, 24000, 36000];
modulated = zeros(size(signals{1}));
N = length(signals{1});
t = (0:N-1)/targetFs;

figure;
for k = 1:3
    carrier = cos(2*pi*Fc(k)*t)';
    mod_sig = signals{k} .* carrier;
    modulated = modulated + mod_sig;
    
    X_mod = fft(mod_sig);
    X_mod_mag = abs(X_mod)/N;
    f = (0:N-1)*(targetFs/N);
    idx = f <= 48000;
    
    subplot(3,1,k);
    plot(f(idx), 2*X_mod_mag(idx));
    xlabel('频率 (Hz)');
    ylabel('幅度');
    title(['语音信号 ', num2str(k), ' 调制到 ', num2str(Fc(k)/1000), ' kHz 后的频谱']);
end

figure;
X_total = fft(modulated);
X_total_mag = abs(X_total)/N;
f = (0:N-1)*(targetFs/N);
idx = f <= 48000;
plot(f(idx), 2*X_total_mag(idx));
xlabel('频率 (Hz)');
ylabel('幅度');
title('三路信号复用后的频谱');

%% 设计巴特沃斯带通滤波器
Fs = 96000;
Rp = 1;
Rs = 40;

Passband = [
     7000 17000;
    19000 29000;
    31000 41000
];

Stopband = [
     6000 18000;
    18000 30000;
    30000 42000
];

numCh = size(Passband,1);
sos_all = cell(numCh,1);
order   = zeros(numCh,1);

for k = 1:numCh
    Wp = Passband(k,:) / (Fs/2);
    Ws = Stopband(k,:) / (Fs/2);

    [n, Wn] = buttord(Wp, Ws, Rp, Rs);
    [z, p, g] = butter(n, Wn, 'bandpass');
    sos_all{k} = zp2sos(z, p, g);
    order(k) = n;

    [H,f] = freqz(sos_all{k}, 4096, Fs);
    magdb = 20*log10(abs(H) + eps);

    figure;
    plot(f/1e3, magdb); grid on;
    xlabel('频率 (kHz)');
    ylabel('幅值 (dB)');
    ylim([-120 20]);
    title(sprintf('第 %d 路信号巴特沃斯带通滤波器 (n = %d)', k, n));
    
end

%% 多路复用信号的带通分离
y_bp = cell(1,3);

for k = 1:3
    y_bp{k} = sosfilt(sos_all{k}, modulated);
    x = y_bp{k};
    N = length(x);
    X = fft(x);
    f = (0:N-1)*(Fs/N);
end

%% 解调三路带通滤波后的信号
fc = [12000, 24000, 36000];
t = (0:length(y_bp{1})-1)'/Fs;

y_demod = cell(1,3);

for k = 1:3
    y_demod{k} = y_bp{k} .* cos(2*pi*fc(k)*t);
    x = y_demod{k};
    N = length(x);
    X = fft(x);
    f = (0:N-1)*(Fs/N);

    figure;
    plot(f(1:N/2)/1e3, 2*abs(X(1:N/2))/N);
    grid on;
    xlabel('频率 (kHz)');
    ylabel('幅度');
    title(['第 ', num2str(k), ' 路解调后频谱']);
end

%% 设计低通巴特沃斯滤波器
Fs = 96000;
Fp = 6000;
Fs_stop = 15000;
Rp = 1;
Rs = 40;

Wp = Fp / (Fs/2);
Ws = Fs_stop / (Fs/2);

[n, Wn] = buttord(Wp, Ws, Rp, Rs);
[z,p,k] = butter(n, Wn, 'low');
sos_lp = zp2sos(z,p,k);

[H,f] = freqz(sos_lp, 4096, Fs);
magdb = 20*log10(abs(H) + eps);

figure;
plot(f/1e3, magdb); grid on;
xlabel('频率 (kHz)');
ylabel('幅值 (dB)');
ylim([-120 5]);
title(sprintf('低通巴特沃斯滤波器 (n=%d)', n));

%% 播放并绘制三路恢复信号时域和频谱（频谱 0–8 kHz）
y_rec = cell(1,3);
maxFreq = 8000;

for k = 1:3
    y_rec{k} = sosfilt(sos_lp, y_demod{k});
    soundsc(y_rec{k}, Fs);
    N = length(y_rec{k});
    t = (0:N-1)/Fs;

    figure;
    subplot(2,1,1);
    if k == 1
        idx_t = t <= 1;
        plot(t(idx_t), y_rec{k}(idx_t));
        xlim([0 1]);
    else
        plot(t, y_rec{k});
    end
    xlabel('时间 (s)');
    ylabel('幅度');
    title(['第 ', num2str(k), ' 路恢复信号 时域波形']);

    % 频域
    X = fft(y_rec{k});
    f = (0:N-1)*(Fs/N);
    idx = f <= maxFreq;
    subplot(2,1,2);
    plot(f(idx)/1e3, 2*abs(X(idx))/N);
    xlabel('频率 (kHz)');
    ylabel('幅度');
    title(['第 ', num2str(k), ' 路恢复信号 频谱 (0–8 kHz)']);
    grid on;

    pause(N/Fs + 1);
end

%% 计算三路信号带通滤波器中心频率相位
Fs = 96000;  

centerFreq = [12000, 24000,36000]; 

for k = 1:3
    sos = sos_all{k};
    [H,f] = freqz(sos, 4096, Fs);  
    phase_rad = unwrap(angle(H));   


    [~, idx] = min(abs(f - centerFreq(k)));
    phi_deg = phase_rad(idx) * 180 / pi;  

    fprintf('第 %d 路中心频率 %d Hz 相移 = %.2f°\n', k, centerFreq(k), phi_deg);

    if cosd(phi_deg) > 0
        fprintf('→ 信号不会翻转\n\n');
    else
        fprintf('→ 信号翻转\n\n');
    end
end