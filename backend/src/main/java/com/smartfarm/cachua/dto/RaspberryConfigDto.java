package com.smartfarm.cachua.dto;

public record RaspberryConfigDto(
        String deviceName,
        String ipAddress,
        String streamUrl
) {}
