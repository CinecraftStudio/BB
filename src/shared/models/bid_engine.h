// =============================================================================
// BLACKBOY Studio OS — Advanced Bid Allocation Engine
// File: src/shared/models/bid_engine.h
// =============================================================================
#pragma once

#include "shot_model.h"
#include <QObject>
#include <QVector>
#include <QString>

namespace BB {

// ─── ValidationResult ────────────────────────────────────────────────────────

struct ValidationResult {
    bool    valid        = true;
    QString message;
    double  overAmount   = 0.0;   // how much over budget
    double  assignedSum  = 0.0;
    double  shotBid      = 0.0;
};

// ─── BidEngine ────────────────────────────────────────────────────────────────

class BidEngine : public QObject {
    Q_OBJECT

public:
    explicit BidEngine(QObject* parent = nullptr);

    // ── RULE 1: Hard constraint validation ───────────────────────────────────
    // Returns true if sum(artistBids) <= shotBid
    static ValidationResult validateBids(double shotBid,
                                         const QVector<ArtistBid>& artistBids);

    // ── FEATURE 1: Auto Distribute Equally ───────────────────────────────────
    // Each Artist Bid = Shot Bid / Number of Artists
    static QVector<double> autoDistribute(double shotBid, int artistCount);

    // Apply auto-distribute to existing ArtistBid list (preserves artist info)
    static QVector<ArtistBid> autoDistributeArtists(double shotBid,
                                                     QVector<ArtistBid> artists);

    // ── FEATURE 2: Scale Proportionally ──────────────────────────────────────
    // New Bid = (Old Bid / Total Old Bid) * New Shot Bid
    static QVector<double> scaleBids(const QVector<double>& oldBids,
                                     double newShotBid);

    static QVector<ArtistBid> scaleProportionally(QVector<ArtistBid> artists,
                                                   double newShotBid);

    // ── FEATURE 3: Over-Allocation Detection ─────────────────────────────────
    static bool isOverAllocated(double shotBid,
                                 const QVector<ArtistBid>& artistBids);

    static double overAllocationAmount(double shotBid,
                                       const QVector<ArtistBid>& artistBids);

    // ── FEATURE 4: Cost Heatmap ───────────────────────────────────────────────
    // Heat Score = Shot Bid / Project Average Bid
    static double calculateHeatScore(double shotBid, double avgProjectBid);

    // Returns: 0=Low(green), 1=Medium(yellow), 2=High(red)
    static int heatLevel(double heatScore);
    static QString heatLevelName(int level);

    // ── Utility ──────────────────────────────────────────────────────────────
    static double sumArtistBids(const QVector<ArtistBid>& bids);
    static double projectAverageBid(const QVector<Shot>& shots);

    // Round to 2 decimal places (financial precision)
    static double round2(double v);

signals:
    void overAllocationDetected(const QString& shotCode, double overAmount);
    void bidUpdated(const QString& shotId);
};

} // namespace BB
