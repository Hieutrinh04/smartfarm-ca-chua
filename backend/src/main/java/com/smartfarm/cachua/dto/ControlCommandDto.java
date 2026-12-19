package com.smartfarm.cachua.dto;

public record ControlCommandDto(
        String system,    // heating | cooling | watering | soilDrying
        boolean on,
        boolean confirmed // true when user confirms a wrong-action safety warning
) {}
