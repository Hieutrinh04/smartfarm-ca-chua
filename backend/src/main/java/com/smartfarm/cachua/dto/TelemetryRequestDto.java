package com.smartfarm.cachua.dto;

public record TelemetryRequestDto(
        double temperature,
        double airHumidity,
        double soilMoisture,
        Integer wifiRssi,
        Long uptimeSeconds,
        String ipAddress,
        String hostname,
        String firmwareVersion
) {}
