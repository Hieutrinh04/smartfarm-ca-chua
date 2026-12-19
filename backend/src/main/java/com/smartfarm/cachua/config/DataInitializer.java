package com.smartfarm.cachua.config;

import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;

import org.springframework.boot.CommandLineRunner;
import org.springframework.stereotype.Component;

import com.smartfarm.cachua.model.ActuatorState;
import com.smartfarm.cachua.model.AlertEvent;
import com.smartfarm.cachua.model.DeviceStatus;
import com.smartfarm.cachua.model.LeafDiagnosis;
import com.smartfarm.cachua.model.SensorReading;
import com.smartfarm.cachua.model.ThresholdConfig;
import com.smartfarm.cachua.repository.ActuatorStateRepository;
import com.smartfarm.cachua.repository.AlertEventRepository;
import com.smartfarm.cachua.repository.DeviceStatusRepository;
import com.smartfarm.cachua.repository.LeafDiagnosisRepository;
import com.smartfarm.cachua.repository.SensorReadingRepository;
import com.smartfarm.cachua.repository.ThresholdConfigRepository;

@Component
public class DataInitializer implements CommandLineRunner {

    private final DeviceStatusRepository deviceRepo;
    private final ThresholdConfigRepository thresholdRepo;
    private final ActuatorStateRepository actuatorRepo;
    private final SensorReadingRepository sensorRepo;
    private final AlertEventRepository alertRepo;
    private final LeafDiagnosisRepository leafRepo;

    public DataInitializer(
            DeviceStatusRepository deviceRepo,
            ThresholdConfigRepository thresholdRepo,
            ActuatorStateRepository actuatorRepo,
            SensorReadingRepository sensorRepo,
            AlertEventRepository alertRepo,
            LeafDiagnosisRepository leafRepo
    ) {
        this.deviceRepo = deviceRepo;
        this.thresholdRepo = thresholdRepo;
        this.actuatorRepo = actuatorRepo;
        this.sensorRepo = sensorRepo;
        this.alertRepo = alertRepo;
        this.leafRepo = leafRepo;
    }

    @Override
    public void run(String... args) {
        if (deviceRepo.count() == 0) {
            DeviceStatus device = new DeviceStatus();
            device.setGreenhouseName("Nhà kính số 1");
            device.setHostname("smartfarm-cachua.local");
            device.setIpAddress("192.168.1.50");
            device.setWifiRssi(-58);
            device.setUptimeSeconds(277200L);
            device.setFirmwareVersion("v2.1");
            device.setOnline(true);
            device.setControlMode("AUTO");
            device.setPushNotificationsEnabled(true);
            device.setLatestMessage("Tự động bật làm mát (quạt + phun sương) vì nhiệt độ 30,2°C vượt ngưỡng 30°C.");
            device.setLastSeenAt(LocalDateTime.now());
            device.setLatestMessageAt(LocalDateTime.now().minusSeconds(12));
            deviceRepo.save(device);
        }

        if (thresholdRepo.count() == 0) {
            thresholdRepo.save(new ThresholdConfig());
        } else {
            // Bản cũ lưu nhầm ngưỡng độ ẩm không khí 18–30% -> chuyển về 65–75% theo Bảng 2.1
            for (ThresholdConfig cfg : thresholdRepo.findAll()) {
                if (cfg.getAirHumidityHigh() <= 40.0 || cfg.getAirHumidityLow() < 30.0) {
                    cfg.setAirHumidityLow(65.0);
                    cfg.setAirHumidityHigh(75.0);
                    thresholdRepo.save(cfg);
                }
            }
        }

        if (actuatorRepo.count() == 0) {
            ActuatorState state = new ActuatorState();
            state.setCoolingOn(true);
            state.syncHardwareFlags();
            actuatorRepo.save(state);
        }

        if (sensorRepo.count() == 0) {
            LocalDateTime now = LocalDateTime.now();
            List<SensorReading> seed = new ArrayList<>();
            // 7-day coarse points
            for (int d = 6; d >= 1; d--) {
                double t = 25.5 + Math.sin(d * 1.1) * 3.8;
                double h = 72.0 + Math.cos(d * 0.9) * 8.0;
                double s = 68.0 + Math.sin(d * 0.7) * 9.0;
                seed.add(new SensorReading(round1(t), round1(h), round1(s), now.minusDays(d)));
            }
            // 24-hour hourly points
            for (int hr = 23; hr >= 1; hr--) {
                double t = 26.8 + Math.sin((24 - hr) / 3.8) * 3.5;
                double h = 74.0 - Math.sin((24 - hr) / 4.0) * 6.0;
                double s = 67.0 + Math.cos((24 - hr) / 5.0) * 5.0;
                seed.add(new SensorReading(round1(t), round1(h), round1(s), now.minusHours(hr)));
            }
            // Recent live points (last 5 minutes)
            double[] temps = {28.9, 29.3, 29.6, 29.9, 30.1, 30.4, 30.2};
            double[] hums = {75.0, 74.8, 74.5, 74.1, 73.9, 73.8, 74.0};
            double[] soils = {67.2, 67.0, 66.8, 66.5, 66.3, 66.1, 66.0};
            for (int i = 0; i < temps.length; i++) {
                seed.add(new SensorReading(temps[i], hums[i], soils[i], now.minusSeconds((long) (temps.length - 1 - i) * 40)));
            }
            sensorRepo.saveAll(seed);
        }

        if (leafRepo.count() == 0) {
            leafRepo.save(new LeafDiagnosis(
                    "Nhiễm nấm",
                    87,
                    "Luống 3",
                    "Ngắt bỏ lá bệnh, giảm độ ẩm, tăng thông gió; phun thuốc gốc đồng hoặc Mancozeb theo nhãn.",
                    false,
                    LocalDateTime.now().minusMinutes(8)
            ));
        }

        if (alertRepo.count() == 0) {
            LocalDateTime now = LocalDateTime.now();
            alertRepo.saveAll(List.of(
                    new AlertEvent(
                            "THRESHOLD",
                            "CRITICAL",
                            "Nhiệt độ vượt ngưỡng cao",
                            "Nhiệt độ đạt 30,2 °C (ngưỡng 30 °C). Đã tự động bật hệ thống làm mát.",
                            false,
                            now.minusMinutes(2)
                    ),
                    new AlertEvent(
                            "LEAF_DISEASE",
                            "WARNING",
                            "Phát hiện bệnh lá: Nhiễm nấm (87%)",
                            "Camera phát hiện dấu hiệu nhiễm nấm ở luống 3. Khuyến nghị ngắt lá bệnh và tăng thông gió.",
                            false,
                            now.minusMinutes(8)
                    ),
                    new AlertEvent(
                            "WRONG_ACTION",
                            "WARNING",
                            "Xác nhận thao tác không khuyến nghị",
                            "Người dùng đã bật tưới thủ công khi độ ẩm đất đang cao (88%).",
                            false,
                            now.minusMinutes(42)
                    ),
                    new AlertEvent(
                            "LEAF_DISEASE",
                            "WARNING",
                            "Phát hiện sâu hại trên lá (74%)",
                            "Camera ghi nhận dấu hiệu sâu ăn lá ở luống 1. Kiểm tra mặt dưới lá và dùng bẫy sinh học.",
                            true,
                            now.minusHours(3)
                    ),
                    new AlertEvent(
                            "THRESHOLD",
                            "INFO",
                            "Độ ẩm đất xuống dưới ngưỡng khô",
                            "Độ ẩm đất giảm còn 57% (ngưỡng 60%). Hệ thống tưới tự động đã kích hoạt 3 phút.",
                            true,
                            now.minusHours(6)
                    )
            ));
        }
    }

    private double round1(double v) {
        return Math.round(v * 10.0) / 10.0;
    }
}
