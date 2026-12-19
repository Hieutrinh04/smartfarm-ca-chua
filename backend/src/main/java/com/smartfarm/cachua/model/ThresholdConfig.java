package com.smartfarm.cachua.model;

import jakarta.persistence.*;
import java.time.LocalDateTime;

@Entity
@Table(name = "threshold_config")
public class ThresholdConfig {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(name = "temp_high", nullable = false)
    private double tempHigh = 30.0;

    @Column(name = "temp_low", nullable = false)
    private double tempLow = 18.0;

    @Column(name = "soil_dry", nullable = false)
    private double soilDry = 55.0;

    @Column(name = "soil_wet", nullable = false)
    private double soilWet = 72.0;

    @Column(name = "air_humidity_low", nullable = false)
    private double airHumidityLow = 65.0;

    @Column(name = "air_humidity_high", nullable = false)
    private double airHumidityHigh = 75.0;

    @Column(name = "updated_at", nullable = false)
    private LocalDateTime updatedAt = LocalDateTime.now();

    public void resetDefaults() {
        this.tempHigh = 30.0;
        this.tempLow = 18.0;
        this.soilDry = 55.0;
        this.soilWet = 72.0;
        this.airHumidityLow = 65.0;
        this.airHumidityHigh = 75.0;
        this.updatedAt = LocalDateTime.now();
    }

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public double getTempHigh() { return tempHigh; }
    public void setTempHigh(double tempHigh) { this.tempHigh = tempHigh; }

    public double getTempLow() { return tempLow; }
    public void setTempLow(double tempLow) { this.tempLow = tempLow; }

    public double getSoilDry() { return soilDry; }
    public void setSoilDry(double soilDry) { this.soilDry = soilDry; }

    public double getSoilWet() { return soilWet; }
    public void setSoilWet(double soilWet) { this.soilWet = soilWet; }

    public double getAirHumidityLow() { return airHumidityLow; }
    public void setAirHumidityLow(double airHumidityLow) { this.airHumidityLow = airHumidityLow; }

    public double getAirHumidityHigh() { return airHumidityHigh; }
    public void setAirHumidityHigh(double airHumidityHigh) { this.airHumidityHigh = airHumidityHigh; }

    public LocalDateTime getUpdatedAt() { return updatedAt; }
    public void setUpdatedAt(LocalDateTime updatedAt) { this.updatedAt = updatedAt; }
}
