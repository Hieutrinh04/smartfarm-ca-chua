package com.smartfarm.cachua.dto;

public record LeafReportDto(
        String diseaseName,
        int confidence,
        String bedLocation,
        String recommendation,
        boolean healthy
) {}
