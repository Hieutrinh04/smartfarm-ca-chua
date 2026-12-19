package com.smartfarm.cachua.dto;

import com.smartfarm.cachua.model.*;
import java.util.List;

public record DashboardSnapshotDto(
        DeviceStatus device,
        ThresholdConfig thresholds,
        ActuatorState actuators,
        SensorReading latestReading,
        LeafDiagnosis latestLeafDiagnosis,
        long unreadAlerts,
        List<AlertEvent> alerts,
        boolean simulatorEnabled,
        boolean esp32HardwareConnected,
        RaspberryPiStatus raspberryPi,
        boolean raspberryPiConnected
) {}
