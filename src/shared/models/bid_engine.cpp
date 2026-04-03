// =============================================================================
// BLACKBOY Studio OS — Bid Engine Implementation
// File: src/shared/models/bid_engine.cpp
// =============================================================================
#include "bid_engine.h"
#include <cmath>
#include <numeric>
#include <algorithm>

namespace BB {

BidEngine::BidEngine(QObject* parent) : QObject(parent) {}

// ─── round2 ──────────────────────────────────────────────────────────────────
double BidEngine::round2(double v) {
    return std::round(v * 100.0) / 100.0;
}

// ─── sumArtistBids ───────────────────────────────────────────────────────────
double BidEngine::sumArtistBids(const QVector<ArtistBid>& bids) {
    double total = 0.0;
    for (const auto& b : bids) total += b.bid;
    return round2(total);
}

// ─── RULE 1: validateBids ─────────────────────────────────────────────────────
//   bool validateBids(float shotBid, vector<float> artistBids)
ValidationResult BidEngine::validateBids(double shotBid,
                                          const QVector<ArtistBid>& artistBids)
{
    ValidationResult r;
    r.shotBid     = shotBid;
    r.assignedSum = sumArtistBids(artistBids);
    r.overAmount  = round2(r.assignedSum - shotBid);
    r.valid       = (r.assignedSum <= shotBid + 1e-6);

    if (!r.valid) {
        r.message = QString("Over-allocation: assigned $%1K exceeds shot bid $%2K by $%3K")
                    .arg(r.assignedSum, 0, 'f', 2)
                    .arg(shotBid,       0, 'f', 2)
                    .arg(r.overAmount,  0, 'f', 2);
    }
    return r;
}

// ─── FEATURE 1: autoDistribute ───────────────────────────────────────────────
//   vector<float> autoDistribute(float shotBid, int artistCount)
QVector<double> BidEngine::autoDistribute(double shotBid, int artistCount) {
    QVector<double> result;
    if (artistCount <= 0) return result;

    double each = round2(shotBid / static_cast<double>(artistCount));

    // Distribute: last artist gets the remainder to avoid rounding drift
    double runningSum = 0.0;
    for (int i = 0; i < artistCount - 1; ++i) {
        result.append(each);
        runningSum += each;
    }
    // Last artist = shot bid - sum of others (keeps sum exact)
    result.append(round2(shotBid - runningSum));
    return result;
}

QVector<ArtistBid> BidEngine::autoDistributeArtists(double shotBid,
                                                      QVector<ArtistBid> artists)
{
    QVector<double> vals = autoDistribute(shotBid, artists.size());
    for (int i = 0; i < artists.size() && i < vals.size(); ++i)
        artists[i].bid = vals[i];
    return artists;
}

// ─── FEATURE 2: scaleBids ────────────────────────────────────────────────────
//   vector<float> scaleBids(vector<float> oldBids, float newShotBid)
//   Formula: New Bid = (Old Bid / Total Old Bid) * New Shot Bid
QVector<double> BidEngine::scaleBids(const QVector<double>& oldBids,
                                      double newShotBid)
{
    QVector<double> result;
    if (oldBids.isEmpty()) return result;

    double oldTotal = 0.0;
    for (double b : oldBids) oldTotal += b;

    if (oldTotal < 1e-9) {
        // Can't scale from zero — fall back to equal distribution
        double each = round2(newShotBid / oldBids.size());
        for (int i = 0; i < oldBids.size(); ++i) result.append(each);
        return result;
    }

    double runningSum = 0.0;
    for (int i = 0; i < oldBids.size() - 1; ++i) {
        double scaled = round2((oldBids[i] / oldTotal) * newShotBid);
        result.append(scaled);
        runningSum += scaled;
    }
    // Last entry absorbs rounding
    result.append(round2(newShotBid - runningSum));
    return result;
}

QVector<ArtistBid> BidEngine::scaleProportionally(QVector<ArtistBid> artists,
                                                    double newShotBid)
{
    QVector<double> oldBids;
    for (const auto& ab : artists) oldBids.append(ab.bid);

    QVector<double> newBids = scaleBids(oldBids, newShotBid);
    for (int i = 0; i < artists.size() && i < newBids.size(); ++i)
        artists[i].bid = newBids[i];
    return artists;
}

// ─── FEATURE 3: Over-allocation ──────────────────────────────────────────────
bool BidEngine::isOverAllocated(double shotBid,
                                 const QVector<ArtistBid>& artistBids)
{
    return sumArtistBids(artistBids) > shotBid + 1e-6;
}

double BidEngine::overAllocationAmount(double shotBid,
                                        const QVector<ArtistBid>& artistBids)
{
    return round2(sumArtistBids(artistBids) - shotBid);
}

// ─── FEATURE 4: Heatmap ──────────────────────────────────────────────────────
//   float calculateHeatScore(float shotBid, float avgBid)
double BidEngine::calculateHeatScore(double shotBid, double avgProjectBid) {
    if (avgProjectBid < 1e-9) return 1.0;
    return round2(shotBid / avgProjectBid);
}

int BidEngine::heatLevel(double heatScore) {
    if (heatScore < 0.90) return 0;  // Low  → green
    if (heatScore < 1.30) return 1;  // Med  → yellow
    return 2;                         // High → red
}

QString BidEngine::heatLevelName(int level) {
    switch (level) {
        case 0: return "LOW";
        case 1: return "MED";
        case 2: return "HIGH";
        default: return "N/A";
    }
}

// ─── projectAverageBid ───────────────────────────────────────────────────────
double BidEngine::projectAverageBid(const QVector<Shot>& shots) {
    if (shots.isEmpty()) return 0.0;
    double total = 0.0;
    for (const auto& s : shots) total += s.bid;
    return round2(total / shots.size());
}

} // namespace BB
