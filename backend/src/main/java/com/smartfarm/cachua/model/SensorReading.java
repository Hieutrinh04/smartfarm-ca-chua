package com.smartfarm.cachua.model;

import jakarta.persistence.*;
import java.time.LocalDateTime;

@Entity
@Table(name = "sensor_readings", indexes = {
        @Index(name = "idx_sensor_recorded_at", columnList = "recorded_at")
})
public class SensorReading {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(nullable = false)
    private double temperature;

    @Column(name = "air_humidity", nullable = false)
    private double airHumidity;

    @Column(name = "soil_moisture", nullable = false)
    private double soilMoisture;

    @Column(name = "recorded_at", nullable = false)
    private LocalDateTime recordedAt = LocalDateTime.now();

    public SensorReading() {}

    public SensorReading(double temperature, double airHumidity, double soilMoisture, LocalDateTime recordedAt) {
        this.temperature = temperature;
        this.airHumidity = airHumidity;
        this.soilMoisture = soilMoisture;
        this.recordedAt = recordedAt;
    }

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public double getTemperature() { return temperature; }
    public void setTemperature(double temperature) { this.temperature = temperature; }

    public double getAirHumidity() { return airHumidity; }
    public void setAirHumidity(double airHumidity) { this.airHumidity = airHumidity; }

    public double getSoilMoisture() { return soilMoisture; }
    public void setSoilMoisture(double soilMoisture) { this.soilMoisture = soilMoisture; }

    public LocalDateTime getRecordedAt() { return recordedAt; }
    public void setRecordedAt(LocalDateTime recordedAt) { this.recordedAt = recordedAt; }
}
