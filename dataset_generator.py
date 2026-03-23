import pandas as pd
import numpy as np
from datetime import datetime, timedelta

print("[SİSTEM] 5 Milyon Satırlık (Devasa) Çoklu Sensör Uçuş Verisi Üretiliyor...")

num_rows = 5_000_000
start_time = datetime(2026, 3, 23, 8, 0, 0)

time_deltas = np.arange(0, num_rows) * 100 
timestamps = [start_time + timedelta(milliseconds=int(ms)) for ms in time_deltas]

# 1. 10 Farklı Sensör Tipi
sensors = [
    'ENG_L', 'ENG_R',           # Motorlar (Sıcaklık: ~85C)
    'BAT_MAIN', 'BAT_BACKUP',   # Bataryalar (Voltaj: ~24V)
    'GPS_01',                   # GPS (Uydu Sayısı: ~12)
    'COMM_LINK',                # Haberleşme (Sinyal Gücü: -50 dBm)
    'PITOT_TUBE',               # Hız Sensörü (Hız: ~55 m/s)
    'ALTIMETER',                # İrtifa (Yükseklik: ~5000 m)
    'GYRO_PITCH', 'GYRO_ROLL'   # Jiroskop (Açısal Hız: ~0 rad/s)
]
sensor_col = np.random.choice(sensors, num_rows)

# 2. Sensörlere Göre Rastgele Değerler ve Gürültüler
print("[MODÜL] Sensör metrikleri ve fiziksel gürültüler hesaplanıyor...")
values = np.zeros(num_rows)
statuses = np.full(num_rows, 'OK', dtype=object)

# Maskeleme işlemleri (Hangi satır hangi sensöre ait)
mask_eng = np.isin(sensor_col, ['ENG_L', 'ENG_R'])
mask_bat = np.isin(sensor_col, ['BAT_MAIN', 'BAT_BACKUP'])
mask_gps = (sensor_col == 'GPS_01')
mask_comm = (sensor_col == 'COMM_LINK')
mask_pitot = (sensor_col == 'PITOT_TUBE')
mask_alt = (sensor_col == 'ALTIMETER')
mask_gyro = np.isin(sensor_col, ['GYRO_PITCH', 'GYRO_ROLL'])

# Normal çalışma değerleri (Gürültülü)
values[mask_eng] = np.random.normal(85.0, 2.0, mask_eng.sum())
values[mask_bat] = np.random.normal(24.0, 0.2, mask_bat.sum()) - (np.linspace(0, 4, mask_bat.sum())) # Batarya uçuş boyunca yavaşça tükenir
values[mask_gps] = np.random.choice([10, 11, 12, 13, 14], mask_gps.sum())
values[mask_comm] = np.random.normal(-50.0, 5.0, mask_comm.sum())
values[mask_pitot] = np.random.normal(55.0, 1.5, mask_pitot.sum())
values[mask_alt] = np.random.normal(5000.0, 10.0, mask_alt.sum())
values[mask_gyro] = np.random.normal(0.0, 0.05, mask_gyro.sum())

# 3. FELAKET SENARYOLARI (Anomali Enjeksiyonu)
print("[MODÜL] 15 Farklı Kritik Arıza ve Kestirimci Senaryo Enjekte Ediliyor...")

# Senaryo 1: Sağ Motor Aşırı Isınma (Uçuşun %70'inden sonra)
idx_70pct = int(num_rows * 0.7)
eng_r_late_mask = (sensor_col == 'ENG_R') & (np.arange(num_rows) > idx_70pct)
values[eng_r_late_mask] += np.linspace(0, 40, eng_r_late_mask.sum())

# Senaryo 2: GPS Sinyal Kaybı / Spoofing (Aniden uydu sayısı 3'e düşer)
gps_fail_mask = mask_gps & (np.random.random(num_rows) < 0.005) # %0.5 ihtimalle
values[gps_fail_mask] = np.random.choice([0, 1, 2, 3], gps_fail_mask.sum())

# Senaryo 3: Haberleşme Linki Kopması (Sinyal -95 dBm altına düşer - Jamming)
comm_fail_mask = mask_comm & (np.random.random(num_rows) < 0.003)
values[comm_fail_mask] = np.random.normal(-100.0, 2.0, comm_fail_mask.sum())

# Senaryo 4: Pitot Tüpü Buzlanması (Hız aniden 0'a düşer)
pitot_fail_mask = mask_pitot & (np.random.random(num_rows) < 0.001)
values[pitot_fail_mask] = 0.0

# Senaryo 5: Ana Batarya Hücre Çökmesi (Voltaj aniden 19V altına iner)
bat_fail_mask = (sensor_col == 'BAT_MAIN') & (np.random.random(num_rows) < 0.002)
values[bat_fail_mask] = np.random.normal(18.0, 0.5, bat_fail_mask.sum())

# Genel donanım "ERROR" durumları (Rastgele paket kayıpları)
statuses[np.random.random(num_rows) < 0.0005] = 'ERROR'

# 4. CSV OLUŞTUR
print("[SİSTEM] Dosya yazılıyor (Yaklaşık 250 MB). Lütfen bekleyin...")
df = pd.DataFrame({
    'TIMESTAMP': [t.strftime('%Y-%m-%dT%H:%M:%S.%f')[:-3] for t in timestamps],
    'SENSOR_ID': sensor_col,
    'STATUS': statuses,
    'METRIC_VAL': np.round(values, 2)
})

df.to_csv('flight_logs.csv', index=False)
print("[BAŞARILI] 5 Milyon satırlık dev veri seti hazır!")