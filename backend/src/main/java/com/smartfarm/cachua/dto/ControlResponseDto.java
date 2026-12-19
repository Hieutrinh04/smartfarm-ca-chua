package com.smartfarm.cachua.dto;

import com.smartfarm.cachua.model.ActuatorState;

public record ControlResponseDto(
        boolean applied,
        boolean requiresConfirmation,
        String warningMessage,
        ActuatorState actuators,
        long unreadAlerts
) {}
