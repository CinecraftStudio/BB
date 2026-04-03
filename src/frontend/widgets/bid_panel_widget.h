// =============================================================================
// BLACKBOY Studio OS — Bid Panel Widget
// File: src/frontend/widgets/bid_panel_widget.h + .cpp
// =============================================================================
#pragma once

#include <QWidget>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QProgressBar>
#include <QFrame>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include "../../shared/models/shot_model.h"
#include "../../shared/models/bid_engine.h"

namespace BB {

// ─── BidMetricCard ────────────────────────────────────────────────────────────
class BidMetricCard : public QFrame {
    Q_OBJECT
public:
    explicit BidMetricCard(const QString& label, QWidget* parent = nullptr);
    void setValue(double v, bool isRed = false, bool isYellow = false);
    void setColor(const QColor& c);

private:
    QLabel* m_label = nullptr;
    QLabel* m_value = nullptr;
};

// ─── BidPanelWidget ───────────────────────────────────────────────────────────
class BidPanelWidget : public QWidget {
    Q_OBJECT

public:
    explicit BidPanelWidget(QWidget* parent = nullptr);

    void loadShot(const Shot& shot);
    void clearPanel();
    void triggerSave();
    void showOverAllocationWarning(double overAmount);
    void hideOverAllocationWarning();

signals:
    void shotSaveRequested(const Shot& shot);
    void bidChanged(const QString& shotId, double newTotal);
    void validationFailed(const QString& msg);

private slots:
    // ── Action buttons ───────────────────────────────────────────────────────
    void onAutoDistribute();
    void onScaleProportionally();
    void onAddArtist();
    void onRemoveArtist(int row);
    void onSave();

    // ── Realtime validation ──────────────────────────────────────────────────
    void onArtistBidChanged(int row, double newBid);
    void validateAndRefresh();

private:
    void setupUI();
    void setupShotHeader();
    void setupBidSummary();
    void setupWarningBox();
    void setupActionButtons();
    void setupArtistTable();
    void setupTechStack();

    void populateFromShot(const Shot& shot);
    void updateBidSummary();
    void updateProgressBar();
    void updateArtistRowStyle(int row, bool over);
    void animateWarning(bool show);
    Shot buildShotFromUI() const;

    // ── Header ───────────────────────────────────────────────────────────────
    QLabel*  m_shotCode   = nullptr;
    QLabel*  m_shotMeta   = nullptr;
    QLabel*  m_statusTag  = nullptr;

    // ── Bid summary cards ────────────────────────────────────────────────────
    BidMetricCard* m_cardShotBid   = nullptr;
    BidMetricCard* m_cardAssigned  = nullptr;
    BidMetricCard* m_cardRemaining = nullptr;
    BidMetricCard* m_cardUtil      = nullptr;

    // ── Progress bar ─────────────────────────────────────────────────────────
    QProgressBar* m_progressBar    = nullptr;
    QLabel*       m_progressLabel  = nullptr;

    // ── Warning box ──────────────────────────────────────────────────────────
    QFrame*  m_warnBox    = nullptr;
    QLabel*  m_warnTitle  = nullptr;
    QLabel*  m_warnText   = nullptr;
    QGraphicsOpacityEffect* m_warnOpacity = nullptr;

    // ── Action buttons ───────────────────────────────────────────────────────
    QPushButton* m_btnAutoDistrib = nullptr;
    QPushButton* m_btnScale       = nullptr;
    QPushButton* m_btnAddArtist   = nullptr;
    QPushButton* m_btnSave        = nullptr;

    // ── Artist table ─────────────────────────────────────────────────────────
    QTableWidget* m_artistTable   = nullptr;

    // ── Tech stack display ───────────────────────────────────────────────────
    QFrame* m_techFrame = nullptr;

    // ── State ────────────────────────────────────────────────────────────────
    Shot         m_currentShot;
    bool         m_hasShot     = false;
    bool         m_isDirty     = false;
    BidEngine    m_engine;
};

} // namespace BB

// ─── Implementation ───────────────────────────────────────────────────────────
// File: src/frontend/widgets/bid_panel_widget.cpp

#include "bid_panel_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QHeaderView>
#include <QMessageBox>
#include <QComboBox>
#include <QPainter>
#include <QUuid>
#include <QDebug>
#include <cmath>

namespace BB {

// ─── BidMetricCard ────────────────────────────────────────────────────────────
BidMetricCard::BidMetricCard(const QString& label, QWidget* parent)
    : QFrame(parent)
{
    setObjectName("bidMetricCard");
    setFrameStyle(QFrame::StyledPanel);
    setMinimumHeight(72);

    QVBoxLayout* l = new QVBoxLayout(this);
    l->setSpacing(2);
    l->setContentsMargins(10, 8, 10, 8);

    m_label = new QLabel(label, this);
    m_label->setObjectName("bidMetricLabel");

    m_value = new QLabel("—", this);
    m_value->setObjectName("bidMetricValue");
    m_value->setFont(QFont("JetBrains Mono", 18, QFont::Bold));

    l->addWidget(m_label, 0, Qt::AlignTop);
    l->addWidget(m_value, 0, Qt::AlignBottom);
}

void BidMetricCard::setValue(double v, bool isRed, bool isYellow) {
    m_value->setText(QString("$%1K").arg(v, 0, 'f', 2));
    QString color = isRed ? "#ef4444" : isYellow ? "#eab308" : "#22c55e";
    m_value->setStyleSheet("color:" + color + ";");
}

// ─── BidPanelWidget ───────────────────────────────────────────────────────────
BidPanelWidget::BidPanelWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void BidPanelWidget::setupUI() {
    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameStyle(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* container = new QWidget;
    scroll->setWidget(container);

    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0,0,0,0);
    outerLayout->addWidget(scroll);

    QVBoxLayout* mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // ── Empty state ──────────────────────────────────────────────────────────
    QLabel* emptyLabel = new QLabel("Select a shot to edit bids", container);
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setObjectName("emptyLabel");
    emptyLabel->setVisible(!m_hasShot);
    mainLayout->addWidget(emptyLabel, 1, Qt::AlignCenter);

    setupShotHeader();
    setupBidSummary();
    setupWarningBox();
    setupActionButtons();
    setupArtistTable();
    setupTechStack();

    // Add all sections to container
    for (auto* w : {m_shotCode->parentWidget()}) mainLayout->addWidget(w);

    mainLayout->addStretch(1);
}

void BidPanelWidget::setupShotHeader() {
    QFrame* hdr = new QFrame;
    hdr->setObjectName("card");
    QVBoxLayout* l = new QVBoxLayout(hdr);

    QHBoxLayout* top = new QHBoxLayout;
    m_shotCode  = new QLabel("—", hdr);
    m_shotCode->setFont(QFont("JetBrains Mono", 17, QFont::Bold));
    m_shotMeta  = new QLabel("", hdr);
    m_shotMeta->setObjectName("shotMeta");
    m_statusTag = new QLabel("", hdr);
    m_statusTag->setObjectName("statusTag");

    top->addWidget(m_shotCode);
    top->addStretch();
    top->addWidget(m_statusTag);

    l->addLayout(top);
    l->addWidget(m_shotMeta);
}

void BidPanelWidget::setupBidSummary() {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    QVBoxLayout* l = new QVBoxLayout(card);

    QLabel* title = new QLabel("BID ALLOCATION ENGINE", card);
    title->setObjectName("cardTitle");
    l->addWidget(title);

    // Metric row
    QHBoxLayout* metrics = new QHBoxLayout;
    metrics->setSpacing(8);
    m_cardShotBid   = new BidMetricCard("SHOT BID",   card);
    m_cardAssigned  = new BidMetricCard("ASSIGNED",   card);
    m_cardRemaining = new BidMetricCard("REMAINING",  card);
    m_cardUtil      = new BidMetricCard("UTILISATION",card);
    metrics->addWidget(m_cardShotBid);
    metrics->addWidget(m_cardAssigned);
    metrics->addWidget(m_cardRemaining);
    metrics->addWidget(m_cardUtil);
    l->addLayout(metrics);

    // Progress bar
    m_progressLabel = new QLabel("ALLOCATION", card);
    m_progressLabel->setObjectName("progressLabel");
    m_progressBar   = new QProgressBar(card);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setFixedHeight(5);
    m_progressBar->setTextVisible(false);
    l->addWidget(m_progressLabel);
    l->addWidget(m_progressBar);
}

void BidPanelWidget::setupWarningBox() {
    m_warnBox = new QFrame;
    m_warnBox->setObjectName("warnBox");
    m_warnBox->setVisible(false);

    m_warnOpacity = new QGraphicsOpacityEffect(m_warnBox);
    m_warnBox->setGraphicsEffect(m_warnOpacity);
    m_warnOpacity->setOpacity(0.0);

    QVBoxLayout* l = new QVBoxLayout(m_warnBox);
    m_warnTitle = new QLabel("⚠ OVER-ALLOCATION DETECTED — SAVE DISABLED");
    m_warnTitle->setObjectName("warnTitle");
    m_warnText  = new QLabel("", m_warnBox);
    m_warnText->setObjectName("warnText");
    m_warnText->setWordWrap(true);
    l->addWidget(m_warnTitle);
    l->addWidget(m_warnText);
}

void BidPanelWidget::setupActionButtons() {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    QVBoxLayout* l = new QVBoxLayout(card);

    QHBoxLayout* btns = new QHBoxLayout;
    btns->setSpacing(6);

    m_btnAutoDistrib = new QPushButton("⚡ AUTO DISTRIBUTE", card);
    m_btnScale       = new QPushButton("↕ SCALE PROPORTIONAL", card);
    m_btnAddArtist   = new QPushButton("+ ARTIST", card);
    m_btnSave        = new QPushButton("✓ SAVE", card);

    m_btnAutoDistrib->setObjectName("btnPrimary");
    m_btnScale->setObjectName("btnOutline");
    m_btnAddArtist->setObjectName("btnOutline");
    m_btnSave->setObjectName("btnGreen");
    m_btnSave->setEnabled(false);

    btns->addWidget(m_btnAutoDistrib);
    btns->addWidget(m_btnScale);
    btns->addWidget(m_btnAddArtist);
    btns->addWidget(m_btnSave);
    l->addLayout(btns);

    connect(m_btnAutoDistrib, &QPushButton::clicked, this, &BidPanelWidget::onAutoDistribute);
    connect(m_btnScale,       &QPushButton::clicked, this, &BidPanelWidget::onScaleProportionally);
    connect(m_btnAddArtist,   &QPushButton::clicked, this, &BidPanelWidget::onAddArtist);
    connect(m_btnSave,        &QPushButton::clicked, this, &BidPanelWidget::onSave);
}

void BidPanelWidget::setupArtistTable() {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    QVBoxLayout* l = new QVBoxLayout(card);

    QLabel* title = new QLabel("ARTIST BID TABLE", card);
    title->setObjectName("cardTitle");
    l->addWidget(title);

    m_artistTable = new QTableWidget(0, 5, card);
    m_artistTable->setHorizontalHeaderLabels(
        {"ARTIST","ROLE","BID $K","SHARE %","ACTION"});
    m_artistTable->horizontalHeader()->setStretchLastSection(false);
    m_artistTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_artistTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_artistTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_artistTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_artistTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_artistTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_artistTable->setAlternatingRowColors(true);
    m_artistTable->verticalHeader()->setVisible(false);
    m_artistTable->setShowGrid(false);
    m_artistTable->setMinimumHeight(160);
    l->addWidget(m_artistTable);
}

// ─── Load Shot ────────────────────────────────────────────────────────────────
void BidPanelWidget::loadShot(const Shot& shot) {
    m_currentShot = shot;
    m_hasShot     = true;
    m_isDirty     = false;
    populateFromShot(shot);
}

void BidPanelWidget::populateFromShot(const Shot& shot) {
    // Header
    m_shotCode->setText(shot.code);
    m_shotMeta->setText(QString("%1  ·  %2 ARTISTS  ·  Heat: %3x")
                        .arg(shot.sequenceId)
                        .arg(shot.assignedBids.size())
                        .arg(shot.heatScore, 0, 'f', 2));
    m_statusTag->setText(Shot::statusToString(shot.status));

    // Artist table
    m_artistTable->blockSignals(true);
    m_artistTable->setRowCount(0);
    for (int i = 0; i < shot.assignedBids.size(); ++i) {
        const auto& ab = shot.assignedBids[i];
        m_artistTable->insertRow(i);

        auto* nameItem = new QTableWidgetItem(ab.artistName);
        auto* roleItem = new QTableWidgetItem(Shot::taskTypeToString(ab.role));
        roleItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);

        // Bid spinbox
        QDoubleSpinBox* spin = new QDoubleSpinBox;
        spin->setRange(0.0, 999.99);
        spin->setDecimals(2);
        spin->setSingleStep(0.1);
        spin->setValue(ab.bid);
        spin->setObjectName("bidSpinbox");
        connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [this, i](double v){ onArtistBidChanged(i, v); });

        double pct = (shot.bid > 0) ? (ab.bid / shot.bid * 100.0) : 0.0;
        auto* pctItem = new QTableWidgetItem(QString("%1%").arg(pct, 0, 'f', 1));
        pctItem->setFlags(pctItem->flags() & ~Qt::ItemIsEditable);

        // Remove button
        QPushButton* rmBtn = new QPushButton("✕");
        rmBtn->setObjectName("rmBtn");
        rmBtn->setFixedSize(24, 24);
        const int row = i;
        connect(rmBtn, &QPushButton::clicked, this, [this, row]{ onRemoveArtist(row); });

        m_artistTable->setItem(i, 0, nameItem);
        m_artistTable->setItem(i, 1, roleItem);
        m_artistTable->setCellWidget(i, 2, spin);
        m_artistTable->setItem(i, 3, pctItem);
        m_artistTable->setCellWidget(i, 4, rmBtn);
    }
    m_artistTable->blockSignals(false);

    updateBidSummary();
    validateAndRefresh();
}

// ─── validateAndRefresh ───────────────────────────────────────────────────────
void BidPanelWidget::validateAndRefresh() {
    if (!m_hasShot) return;

    // Rebuild bids from UI spinboxes
    QVector<ArtistBid> bids;
    for (int r = 0; r < m_artistTable->rowCount(); ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        if (!spin) continue;
        ArtistBid ab;
        ab.artistName = m_artistTable->item(r, 0) ?
                        m_artistTable->item(r, 0)->text() : "";
        ab.bid = spin->value();
        bids.append(ab);
    }

    ValidationResult vr = BidEngine::validateBids(m_currentShot.bid, bids);
    bool over = !vr.valid;

    m_btnSave->setEnabled(!over);

    if (over) {
        showOverAllocationWarning(vr.overAmount);
        m_progressBar->setStyleSheet("QProgressBar::chunk{background:#ef4444;}");
    } else {
        hideOverAllocationWarning();
        double pct = m_currentShot.bid > 0 ?
                     (vr.assignedSum / m_currentShot.bid * 100.0) : 0.0;
        QString barColor = pct > 85 ? "#eab308" : "#22c55e";
        m_progressBar->setStyleSheet(
            QString("QProgressBar::chunk{background:%1;}").arg(barColor));
    }
    updateBidSummary();
    updateProgressBar();
}

void BidPanelWidget::updateBidSummary() {
    if (!m_hasShot) return;

    // Collect current bids from spinboxes
    double assigned = 0.0;
    for (int r = 0; r < m_artistTable->rowCount(); ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        if (spin) assigned += spin->value();
    }
    assigned = BidEngine::round2(assigned);
    double rem  = BidEngine::round2(m_currentShot.bid - assigned);
    double util = m_currentShot.bid > 0 ? (assigned / m_currentShot.bid * 100.0) : 0.0;
    bool over   = assigned > m_currentShot.bid + 1e-6;

    m_cardShotBid->setValue(m_currentShot.bid);
    m_cardAssigned->setValue(assigned, over, util > 85 && !over);
    m_cardRemaining->setValue(rem, rem < 0, rem < 0.5 && rem >= 0);
    m_cardUtil->setValue(util, over, util > 85 && !over);
}

void BidPanelWidget::updateProgressBar() {
    double assigned = 0.0;
    for (int r = 0; r < m_artistTable->rowCount(); ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        if (spin) assigned += spin->value();
    }
    int pct = m_currentShot.bid > 0 ?
              static_cast<int>(assigned / m_currentShot.bid * 100.0) : 0;
    m_progressBar->setValue(std::min(pct, 100));
    m_progressLabel->setText(QString("ALLOCATION   %1%").arg(pct));
}

// ─── Action slots ─────────────────────────────────────────────────────────────

// ── FEATURE 1: Auto Distribute ────────────────────────────────────────────────
void BidPanelWidget::onAutoDistribute() {
    int n = m_artistTable->rowCount();
    if (n == 0) return;

    QVector<double> vals = BidEngine::autoDistribute(m_currentShot.bid, n);
    m_artistTable->blockSignals(true);
    for (int r = 0; r < n && r < vals.size(); ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        if (spin) spin->setValue(vals[r]);
    }
    m_artistTable->blockSignals(false);
    m_isDirty = true;
    validateAndRefresh();
}

// ── FEATURE 2: Scale Proportionally ──────────────────────────────────────────
void BidPanelWidget::onScaleProportionally() {
    int n = m_artistTable->rowCount();
    if (n == 0) return;

    QVector<double> oldBids;
    for (int r = 0; r < n; ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        oldBids.append(spin ? spin->value() : 0.0);
    }

    QVector<double> newBids = BidEngine::scaleBids(oldBids, m_currentShot.bid);
    m_artistTable->blockSignals(true);
    for (int r = 0; r < n && r < newBids.size(); ++r) {
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        if (spin) spin->setValue(newBids[r]);
    }
    m_artistTable->blockSignals(false);
    m_isDirty = true;
    validateAndRefresh();
}

void BidPanelWidget::onAddArtist() {
    int row = m_artistTable->rowCount();
    m_artistTable->insertRow(row);

    m_artistTable->setItem(row, 0, new QTableWidgetItem("New Artist"));
    m_artistTable->setItem(row, 1, new QTableWidgetItem("COMP"));

    QDoubleSpinBox* spin = new QDoubleSpinBox;
    spin->setRange(0.0, 999.99);
    spin->setDecimals(2);
    spin->setValue(0.0);
    connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this, row](double v){ onArtistBidChanged(row, v); });
    m_artistTable->setCellWidget(row, 2, spin);
    m_artistTable->setItem(row, 3, new QTableWidgetItem("0.0%"));

    QPushButton* rmBtn = new QPushButton("✕");
    rmBtn->setObjectName("rmBtn");
    rmBtn->setFixedSize(24, 24);
    connect(rmBtn, &QPushButton::clicked, this, [this, row]{ onRemoveArtist(row); });
    m_artistTable->setCellWidget(row, 4, rmBtn);

    m_isDirty = true;
    validateAndRefresh();
}

void BidPanelWidget::onRemoveArtist(int row) {
    m_artistTable->removeRow(row);
    m_isDirty = true;
    validateAndRefresh();
}

void BidPanelWidget::onArtistBidChanged(int row, double newBid) {
    Q_UNUSED(row) Q_UNUSED(newBid)
    m_isDirty = true;
    validateAndRefresh();
}

void BidPanelWidget::onSave() {
    if (!m_hasShot) return;

    Shot updated = buildShotFromUI();
    ValidationResult vr = BidEngine::validateBids(updated.bid, updated.assignedBids);
    if (!vr.valid) {
        showOverAllocationWarning(vr.overAmount);
        return;
    }
    m_isDirty = false;
    emit shotSaveRequested(updated);
}

// ─── Warning box ──────────────────────────────────────────────────────────────
void BidPanelWidget::showOverAllocationWarning(double overAmount) {
    m_warnBox->setVisible(true);
    m_warnText->setText(
        QString("validateBids() FAILED: assigned total exceeds shot bid by +$%1K\n"
                "→ Run AUTO DISTRIBUTE or SCALE PROPORTIONALLY to resolve")
        .arg(overAmount, 0, 'f', 2));
    animateWarning(true);
    m_btnSave->setEnabled(false);
}

void BidPanelWidget::hideOverAllocationWarning() {
    animateWarning(false);
    m_btnSave->setEnabled(true);
}

void BidPanelWidget::animateWarning(bool show) {
    auto* anim = new QPropertyAnimation(m_warnOpacity, "opacity", this);
    anim->setDuration(300);
    anim->setStartValue(m_warnOpacity->opacity());
    anim->setEndValue(show ? 1.0 : 0.0);
    connect(anim, &QPropertyAnimation::finished, [this, show]{
        if (!show) m_warnBox->setVisible(false);
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

// ─── buildShotFromUI ─────────────────────────────────────────────────────────
Shot BidPanelWidget::buildShotFromUI() const {
    Shot s = m_currentShot;
    s.assignedBids.clear();
    for (int r = 0; r < m_artistTable->rowCount(); ++r) {
        ArtistBid ab;
        ab.artistName = m_artistTable->item(r, 0) ?
                        m_artistTable->item(r, 0)->text() : "";
        ab.role = Shot::taskTypeFromString(
            m_artistTable->item(r, 1) ? m_artistTable->item(r, 1)->text() : "COMP");
        auto* spin = qobject_cast<QDoubleSpinBox*>(m_artistTable->cellWidget(r, 2));
        ab.bid = spin ? spin->value() : 0.0;
        s.assignedBids.append(ab);
    }
    return s;
}

void BidPanelWidget::clearPanel() {
    m_hasShot   = false;
    m_isDirty   = false;
    m_currentShot = Shot{};
    m_artistTable->setRowCount(0);
    m_shotCode->setText("—");
    m_shotMeta->setText("");
    hideOverAllocationWarning();
}

void BidPanelWidget::triggerSave() { onSave(); }

} // namespace BB
