package com.smartfarm.cachua.dto;

public record ThresholdUpdateDto(
        double tempHigh,
        double tempLow,
        double soilDry,
        double soilWet,
        double airHumidityLow,
        double airHumidityHigh
) {}
