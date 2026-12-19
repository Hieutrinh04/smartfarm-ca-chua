package com.smartfarm.cachua.repository;

import com.smartfarm.cachua.model.AlertEvent;
import org.springframework.data.jpa.repository.JpaRepository;

import java.util.List;

public interface AlertEventRepository extends JpaRepository<AlertEvent, Long> {
    List<AlertEvent> findTop50ByOrderByCreatedAtDesc();
    List<AlertEvent> findTop50ByCategoryOrderByCreatedAtDesc(String category);
    long countByReadFalse();
    List<AlertEvent> findByReadFalse();
}
