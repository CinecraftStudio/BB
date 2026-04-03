// =============================================================================
// BLACKBOY Studio OS — Shared Models Header
// File: src/shared/models/shot_model.h
// Language: C++17
// =============================================================================
#pragma once

#include <QString>
#include <QVector>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>

namespace BB {

// ─── Enums ────────────────────────────────────────────────────────────────────

enum class ShotStatus {
    WIP,
    REVIEW,
    DONE,
    HOLD,
    OMIT
};

enum class TaskType {
    COMP,
    FX,
    ANIM,
    LIGHT,
    ROTO,
    GRADE,
    LAYOUT,
    MATCHMOVE
};

// ─── ArtistBid ────────────────────────────────────────────────────────────────

struct ArtistBid {
    QString  artistId;
    QString  artistName;
    TaskType role      = TaskType::COMP;
    double   bid       = 0.0;
    QString  status    = "WIP";

    QJsonObject toJson() const;
    static ArtistBid fromJson(const QJsonObject& obj);
};

// ─── Shot ─────────────────────────────────────────────────────────────────────

struct Shot {
    QString            id;
    QString            code;           // e.g. "SH_001"
    QString            sequenceId;
    QString            projectId;
    double             bid            = 0.0;   // shot total bid (K$)
    QVector<ArtistBid> assignedBids;
    ShotStatus         status         = ShotStatus::WIP;
    double             heatScore      = 0.0;   // computed
    QString            description;
    QDateTime          createdAt;
    QDateTime          updatedAt;
    QString            thumbnailUrl;
    QString            reviewUrl;

    // ── Computed helpers ──
    double assignedTotal() const;
    double remaining() const;
    double utilisation() const;         // 0..1
    bool   isOverAllocated() const;

    QJsonObject toJson() const;
    static Shot fromJson(const QJsonObject& obj);

    static QString statusToString(ShotStatus s);
    static ShotStatus statusFromString(const QString& s);
    static QString taskTypeToString(TaskType t);
    static TaskType taskTypeFromString(const QString& s);
};

} // namespace BB
