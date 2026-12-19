package com.smartfarm.cachua.dto;

public record RaspberryHeartbeatDto(
        String deviceName,
        String hostname,
        String ipAddress,
        String streamUrl,
        Double cpuTemp,
        Double cpuUsage,
        Double memoryUsage,
        Long uptimeSeconds,
        Boolean cameraReady,
        String aiModel,
        String latestNote
) {}
