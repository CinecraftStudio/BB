// src/frontend/dialogs/add_artist_dialog.h
#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include "../../shared/models/shot_model.h"
#include "../../shared/models/project_model.h"
namespace BB {
class AddArtistDialog : public QDialog {
    Q_OBJECT
public:
    explicit AddArtistDialog(QWidget* parent=nullptr);
    Shot    getShot()    const;
    Artist  getArtist()  const;
    Project getProject() const;
private:
    void setupUI();
    QLineEdit*      m_nameEdit   = nullptr;
    QDoubleSpinBox* m_bidSpin    = nullptr;
    QComboBox*      m_statusBox  = nullptr;
    QDialogButtonBox* m_buttons  = nullptr;
};
} // namespace BB
