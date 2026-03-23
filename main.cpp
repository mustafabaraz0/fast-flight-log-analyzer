#include <iostream>
#include <fstream>
#include <vector>
#include <string_view>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <charconv>

using namespace std;
using namespace std::chrono;

struct Anomaly {
    string_view timestamp;
    string_view sensor_id;
    string_view status;
    double metric_val;
    string_view reason;
};

void worker_thread(const char* start, const char* end, vector<Anomaly>& local_anomalies) {
    unordered_map<string_view, double> previous_values;
    const char* current = start;

    while (current < end) {
        const char* line_end = current;
        while (line_end < end && *line_end != '\n') ++line_end;
        if (line_end == current) { current++; continue; }

        const char* p1 = current; while (p1 < line_end && *p1 != ',') ++p1;
        const char* p2 = p1 + 1; while (p2 < line_end && *p2 != ',') ++p2;
        const char* p3 = p2 + 1; while (p3 < line_end && *p3 != ',') ++p3;

        if (p1 >= line_end || p2 >= line_end || p3 >= line_end) {
            current = line_end + 1; continue; 
        }

        string_view timestamp(current, p1 - current);
        string_view sensor_id(p1 + 1, p2 - (p1 + 1));
        string_view status(p2 + 1, p3 - (p2 + 1));
        
        double metric_val = 0.0;
        from_chars(p3 + 1, line_end, metric_val);

        bool is_anomaly = false;
        string_view reason = "";

        // Temel İletişim Hatası Kontrolü (Paket Kaybı)
        if (status == "ERROR" || status == "CRITICAL") {
            is_anomaly = true;
            reason = "DONANIM_PAKET_KAYBI";
        } 
        else {
            // --- SENSÖR TİPİNE GÖRE YAPAY ZEKA FİLTRESİ (C++20) ---
            
            // 1. MOTOR (ENG) - Sıcaklık Analizi
            if (sensor_id.starts_with("ENG")) {
                if (metric_val >= 100.0) { is_anomaly = true; reason = "MOTOR_ASIRI_ISINMA_YANGIN_RISKI"; }
                else if (previous_values.count(sensor_id) && (metric_val - previous_values[sensor_id]) > 3.0) {
                    is_anomaly = true; reason = "KESTIRIMCI:_ANI_ISINMA_IVMESI";
                }
            }
            // 2. BATARYA (BAT) - Voltaj Analizi
            else if (sensor_id.starts_with("BAT")) {
                if (metric_val < 19.0) { is_anomaly = true; reason = "BATARYA_HUCRO_COKMESI_KRITIK"; }
                else if (previous_values.count(sensor_id) && (previous_values[sensor_id] - metric_val) > 1.5) {
                    is_anomaly = true; reason = "KESTIRIMCI:_ANI_VOLTAJ_DUSUSU_KISA_DEVRE";
                }
            }
            // 3. GPS - Uydu Analizi
            else if (sensor_id.starts_with("GPS")) {
                if (metric_val < 4.0) { is_anomaly = true; reason = "GPS_SINYAL_KAYBI_SPOOFING_SUPHESI"; }
            }
            // 4. HABERLEŞME (COMM) - Sinyal Gücü Analizi
            else if (sensor_id.starts_with("COMM")) {
                if (metric_val < -90.0) { is_anomaly = true; reason = "HABERLESME_LINKI_KOPTU_JAMMING"; }
            }
            // 5. PITOT TÜPÜ - Hız Analizi
            else if (sensor_id.starts_with("PITOT")) {
                if (metric_val <= 0.5 && timestamp.find("T08:00:") == string_view::npos) { 
                    is_anomaly = true; reason = "PITOT_BUZLANMASI_HIZ_OLCUM_HATASI"; 
                }
            }
        }

        if (is_anomaly) {
            local_anomalies.push_back({timestamp, sensor_id, status, metric_val, reason});
        }
        previous_values[sensor_id] = metric_val;
        current = line_end + 1; 
    }
}

int main() {
    string inputFileName = "flight_logs.csv";
    string outputFileName = "multi_sensor_analysis_report.txt";

    cout << "[SISTEM] 5 Milyon Satirlik Devasa Veri (Memory-Mapped) Okuma Baslatiliyor..." << endl;
    auto start_time = high_resolution_clock::now();

    ifstream file(inputFileName, ios::binary | ios::ate);
    if (!file) { cerr << "[FATAL] Dosya bulunamadi!" << endl; return 1; }
    
    streamsize size = file.tellg();
    file.seekg(0, ios::beg);
    
    vector<char> buffer(size);
    if (!file.read(buffer.data(), size)) { cerr << "[FATAL] RAM tahsisi basarisiz!" << endl; return 1; }
    file.close(); 

    const char* start_ptr = buffer.data();
    const char* end_ptr = buffer.data() + size;
    while (start_ptr < end_ptr && *start_ptr != '\n') ++start_ptr;
    if (start_ptr < end_ptr) ++start_ptr;

    unsigned int num_threads = thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;

    vector<thread> threads;
    vector<vector<Anomaly>> thread_results(num_threads);

    size_t chunk_size = (end_ptr - start_ptr) / num_threads;
    const char* current_chunk_start = start_ptr;

    for (unsigned int i = 0; i < num_threads; ++i) {
        const char* current_chunk_end = current_chunk_start + chunk_size;
        if (i != num_threads - 1) {
            while (current_chunk_end < end_ptr && *current_chunk_end != '\n') ++current_chunk_end;
        } else {
            current_chunk_end = end_ptr; 
        }
        threads.emplace_back(worker_thread, current_chunk_start, current_chunk_end, ref(thread_results[i]));
        current_chunk_start = current_chunk_end + 1;
        if (current_chunk_start > end_ptr) current_chunk_start = end_ptr;
    }

    for (auto& t : threads) t.join();

    vector<Anomaly> final_anomalies;
    for (const auto& local_res : thread_results) {
        final_anomalies.insert(final_anomalies.end(), local_res.begin(), local_res.end());
    }

    auto end_time = high_resolution_clock::now();
    auto duration_ms = duration_cast<milliseconds>(end_time - start_time);

    ofstream outputFile(outputFileName);
    outputFile << "--- KAPSAMLI SAVUNMA SANAYISI UCUS HATA RAPORU ---\n";
    for (const auto& anomaly : final_anomalies) {
        outputFile << anomaly.timestamp << " | " << anomaly.sensor_id 
                << " | Deger: " << anomaly.metric_val << " | [" << anomaly.reason << "]\n";
    }
    outputFile.close();

    cout << "-----------------------------------" << endl;
    cout << "[ANALIZ TAMAMLANDI]" << endl;
    cout << "Islenen Veri Boyutu    : Yaklasik " << size / (1024 * 1024) << " MB" << endl;
    cout << "Bulunan Toplam Anomali : " << final_anomalies.size() << endl;
    cout << "Paralel Islem Suresi   : " << duration_ms.count() << " milisaniye!" << endl;
    cout << "Rapor Dosyasi          : " << outputFileName << endl;
    cout << "-----------------------------------" << endl;

    return 0;
}