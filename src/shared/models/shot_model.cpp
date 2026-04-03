// =============================================================================
// BLACKBOY Studio OS — Shot Model Implementation
// File: src/shared/models/shot_model.cpp
// =============================================================================
#include "shot_model.h"
#include <QJsonDocument>
#include <numeric>
#include <algorithm>

namespace BB {

// ─── ArtistBid ────────────────────────────────────────────────────────────────

QJsonObject ArtistBid::toJson() const {
    return QJsonObject{
        {"artist_id",   artistId},
        {"artist_name", artistName},
        {"role",        Shot::taskTypeToString(role)},
        {"bid",         bid},
        {"status",      status}
    };
}

ArtistBid ArtistBid::fromJson(const QJsonObject& obj) {
    ArtistBid ab;
    ab.artistId   = obj["artist_id"].toString();
    ab.artistName = obj["artist_name"].toString();
    ab.role       = Shot::taskTypeFromString(obj["role"].toString());
    ab.bid        = obj["bid"].toDouble();
    ab.status     = obj["status"].toString("WIP");
    return ab;
}

// ─── Shot helpers ─────────────────────────────────────────────────────────────

double Shot::assignedTotal() const {
    double total = 0.0;
    for (const auto& ab : assignedBids) total += ab.bid;
    return total;
}

double Shot::remaining() const {
    return bid - assignedTotal();
}

double Shot::utilisation() const {
    return (bid > 0.0) ? std::min(assignedTotal() / bid, 1.0) : 0.0;
}

bool Shot::isOverAllocated() const {
    return assignedTotal() > bid + 1e-6;
}

// ─── JSON serialisation ───────────────────────────────────────────────────────

QJsonObject Shot::toJson() const {
    QJsonArray bidsArr;
    for (const auto& ab : assignedBids) bidsArr.append(ab.toJson());

    return QJsonObject{
        {"_id",           id},
        {"shot_code",     code},
        {"sequence_id",   sequenceId},
        {"project_id",    projectId},
        {"bid",           bid},
        {"assigned_bids", bidsArr},
        {"status",        statusToString(status)},
        {"heat_score",    heatScore},
        {"description",   description},
        {"created_at",    createdAt.toString(Qt::ISODate)},
        {"updated_at",    updatedAt.toString(Qt::ISODate)},
        {"thumbnail_url", thumbnailUrl},
        {"review_url",    reviewUrl}
    };
}

Shot Shot::fromJson(const QJsonObject& obj) {
    Shot s;
    s.id           = obj["_id"].toString();
    s.code         = obj["shot_code"].toString();
    s.sequenceId   = obj["sequence_id"].toString();
    s.projectId    = obj["project_id"].toString();
    s.bid          = obj["bid"].toDouble();
    s.status       = statusFromString(obj["status"].toString());
    s.heatScore    = obj["heat_score"].toDouble();
    s.description  = obj["description"].toString();
    s.createdAt    = QDateTime::fromString(obj["created_at"].toString(), Qt::ISODate);
    s.updatedAt    = QDateTime::fromString(obj["updated_at"].toString(), Qt::ISODate);
    s.thumbnailUrl = obj["thumbnail_url"].toString();
    s.reviewUrl    = obj["review_url"].toString();

    const QJsonArray arr = obj["assigned_bids"].toArray();
    for (const auto& v : arr)
        s.assignedBids.append(ArtistBid::fromJson(v.toObject()));

    return s;
}

// ─── String conversions ───────────────────────────────────────────────────────

QString Shot::statusToString(ShotStatus s) {
    switch (s) {
        case ShotStatus::WIP:    return "WIP";
        case ShotStatus::REVIEW: return "REV";
        case ShotStatus::DONE:   return "DONE";
        case ShotStatus::HOLD:   return "HOLD";
        case ShotStatus::OMIT:   return "OMIT";
    }
    return "WIP";
}

ShotStatus Shot::statusFromString(const QString& s) {
    if (s == "REV")  return ShotStatus::REVIEW;
    if (s == "DONE") return ShotStatus::DONE;
    if (s == "HOLD") return ShotStatus::HOLD;
    if (s == "OMIT") return ShotStatus::OMIT;
    return ShotStatus::WIP;
}

QString Shot::taskTypeToString(TaskType t) {
    switch (t) {
        case TaskType::COMP:      return "COMP";
        case TaskType::FX:        return "FX";
        case TaskType::ANIM:      return "ANIM";
        case TaskType::LIGHT:     return "LIGHT";
        case TaskType::ROTO:      return "ROTO";
        case TaskType::GRADE:     return "GRADE";
        case TaskType::LAYOUT:    return "LAYOUT";
        case TaskType::MATCHMOVE: return "MATCHMOVE";
    }
    return "COMP";
}

TaskType Shot::taskTypeFromString(const QString& s) {
    if (s == "FX")        return TaskType::FX;
    if (s == "ANIM")      return TaskType::ANIM;
    if (s == "LIGHT")     return TaskType::LIGHT;
    if (s == "ROTO")      return TaskType::ROTO;
    if (s == "GRADE")     return TaskType::GRADE;
    if (s == "LAYOUT")    return TaskType::LAYOUT;
    if (s == "MATCHMOVE") return TaskType::MATCHMOVE;
    return TaskType::COMP;
}

} // namespace BB
