package com.smartfarm.cachua.repository;

import com.smartfarm.cachua.model.SensorReading;
import org.springframework.data.jpa.repository.JpaRepository;

import java.time.LocalDateTime;
import java.util.List;
import java.util.Optional;

public interface SensorReadingRepository extends JpaRepository<SensorReading, Long> {
    Optional<SensorReading> findTopByOrderByRecordedAtDesc();
    List<SensorReading> findByRecordedAtAfterOrderByRecordedAtAsc(LocalDateTime since);
    List<SensorReading> findTop60ByOrderByRecordedAtDesc();
}
