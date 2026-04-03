// src/frontend/dialogs/add_artist_dialog.cpp
#include "add_artist_dialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QUuid>
namespace BB {
AddArtistDialog::AddArtistDialog(QWidget* p) : QDialog(p) { setupUI(); }
void AddArtistDialog::setupUI() {
    setWindowTitle("Add Artist");
    setMinimumWidth(380);
    auto* l = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    m_nameEdit = new QLineEdit(this);
    m_bidSpin  = new QDoubleSpinBox(this); m_bidSpin->setRange(0,999.99); m_bidSpin->setDecimals(2);
    m_statusBox= new QComboBox(this); m_statusBox->addItems({"WIP","REV","DONE","HOLD"});
    form->addRow("Name / Code:", m_nameEdit);
    form->addRow("Bid ():",    m_bidSpin);
    form->addRow("Status:",      m_statusBox);
    l->addLayout(form);
    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    l->addWidget(m_buttons);
}
Shot AddArtistDialog::getShot() const {
    Shot s; s.id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    s.code=m_nameEdit->text(); s.bid=m_bidSpin->value();
    s.status=Shot::statusFromString(m_statusBox->currentText());
    return s;
}
Artist AddArtistDialog::getArtist() const {
    Artist a; a.id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    a.name=m_nameEdit->text(); return a;
}
Project AddArtistDialog::getProject() const {
    Project p; p.id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    p.name=m_nameEdit->text(); p.budget=m_bidSpin->value(); return p;
}
} // namespace BB
