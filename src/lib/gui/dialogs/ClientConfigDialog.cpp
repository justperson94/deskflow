/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ClientConfigDialog.h"
#include "ui_ClientConfigDialog.h"

#include "common/Settings.h"

#include <QPushButton>

ClientConfigDialog::ClientConfigDialog(QWidget *parent) : QDialog(parent), ui(new Ui::ClientConfigDialog)
{
  ui->setupUi(this);
#if !defined(Q_OS_MACOS)
  ui->groupMacReliability->setVisible(false);
#endif
  updateText();
  initConnections();
  load();
  setButtonBoxEnabledButtons();
}

ClientConfigDialog::~ClientConfigDialog()
{
  delete ui;
}

void ClientConfigDialog::changeEvent(QEvent *e)
{
  QDialog::changeEvent(e);
  if (e->type() == QEvent::LanguageChange) {
    ui->retranslateUi(this);
    updateText();
  }
}

void ClientConfigDialog::updateText() const
{
  ui->buttonBox->button(QDialogButtonBox::Save)->setToolTip(tr("Close and save changes"));
  ui->buttonBox->button(QDialogButtonBox::Cancel)->setToolTip(tr("Close and forget changes"));
  ui->buttonBox->button(QDialogButtonBox::Reset)->setToolTip(tr("Reset to stored values"));
  ui->buttonBox->button(QDialogButtonBox::RestoreDefaults)->setToolTip(tr("Reset to default values"));
}

void ClientConfigDialog::initConnections() const
{
  connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ClientConfigDialog::save);
  connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(ui->buttonBox->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, &ClientConfigDialog::load);
  connect(
      ui->buttonBox->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this,
      &ClientConfigDialog::resetToDefault
  );

  connect(
      ui->cbDynamicConnectTime, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons
  );
  connect(ui->cbRestartOnWake, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->cbMemoryWatchdog, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->cbMemoryWatchdog, &QCheckBox::toggled, ui->sbMemoryWatchdogLimit, &QSpinBox::setEnabled);
  connect(ui->sbMemoryWatchdogLimit, &QSpinBox::valueChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->sbClipboardReceiveLimit, &QSpinBox::valueChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(
      ui->cbForwardLogsToServer, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons
  );
  connect(ui->cbLanguageSync, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->cbYScrollInvert, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->sbYScrollScale, &QDoubleSpinBox::valueChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->cbXScrollInvert, &QCheckBox::checkStateChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
  connect(ui->sbXScrollScale, &QDoubleSpinBox::valueChanged, this, &ClientConfigDialog::setButtonBoxEnabledButtons);
}

bool ClientConfigDialog::isModified() const
{
  return (ui->cbDynamicConnectTime->isChecked() != Settings::value(Settings::Client::DynamicConnectionRetry).toBool()
         ) ||
         (ui->cbRestartOnWake->isChecked() != Settings::value(Settings::Client::RestartOnWake).toBool()) ||
         (ui->cbMemoryWatchdog->isChecked() != Settings::value(Settings::Client::MemoryWatchdog).toBool()) ||
         (ui->sbMemoryWatchdogLimit->value() != Settings::value(Settings::Client::MemoryWatchdogLimitMb).toInt()) ||
         (ui->sbClipboardReceiveLimit->value() != Settings::value(Settings::Client::ClipboardReceiveLimitMb).toInt()) ||
         (ui->cbForwardLogsToServer->isChecked() != Settings::value(Settings::Client::ForwardLogsToServer).toBool()) ||
         (ui->cbLanguageSync->isChecked() != Settings::value(Settings::Client::LanguageSync).toBool()) ||
         (ui->cbYScrollInvert->isChecked() != Settings::value(Settings::Client::InvertYScroll).toBool()) ||
         (ui->sbYScrollScale->value() != Settings::value(Settings::Client::YScrollScale).toDouble()) ||
         (ui->cbXScrollInvert->isChecked() != Settings::value(Settings::Client::InvertXScroll).toBool()) ||
         (ui->sbXScrollScale->value() != Settings::value(Settings::Client::XScrollScale).toDouble());
}

bool ClientConfigDialog::isDefault() const
{
  return (ui->cbDynamicConnectTime->isChecked() ==
          Settings::defaultValue(Settings::Client::DynamicConnectionRetry).toBool()) &&
         (ui->cbRestartOnWake->isChecked() == Settings::defaultValue(Settings::Client::RestartOnWake).toBool()) &&
         (ui->cbMemoryWatchdog->isChecked() == Settings::defaultValue(Settings::Client::MemoryWatchdog).toBool()) &&
         (ui->sbMemoryWatchdogLimit->value() == Settings::defaultValue(Settings::Client::MemoryWatchdogLimitMb).toInt()
         ) &&
         (ui->sbClipboardReceiveLimit->value() ==
          Settings::defaultValue(Settings::Client::ClipboardReceiveLimitMb).toInt()) &&
         (ui->cbForwardLogsToServer->isChecked() ==
          Settings::defaultValue(Settings::Client::ForwardLogsToServer).toBool()) &&
         (ui->cbLanguageSync->isChecked() == Settings::defaultValue(Settings::Client::LanguageSync).toBool()) &&
         (ui->cbYScrollInvert->isChecked() == Settings::defaultValue(Settings::Client::InvertYScroll).toBool()) &&
         (ui->sbYScrollScale->value() == Settings::defaultValue(Settings::Client::YScrollScale).toDouble()) &&
         (ui->cbXScrollInvert->isChecked() == Settings::defaultValue(Settings::Client::InvertXScroll).toBool()) &&
         (ui->sbXScrollScale->value() == Settings::defaultValue(Settings::Client::XScrollScale).toDouble());
}

void ClientConfigDialog::setButtonBoxEnabledButtons() const
{
  const bool modified = isModified();
  ui->buttonBox->button(QDialogButtonBox::Save)->setEnabled(modified);
  ui->buttonBox->button(QDialogButtonBox::Reset)->setEnabled(modified);
  ui->buttonBox->button(QDialogButtonBox::RestoreDefaults)->setEnabled(!isDefault());
}

void ClientConfigDialog::load()
{
  ui->cbDynamicConnectTime->setChecked(Settings::value(Settings::Client::DynamicConnectionRetry).toBool());
  ui->cbRestartOnWake->setChecked(Settings::value(Settings::Client::RestartOnWake).toBool());
  ui->cbMemoryWatchdog->setChecked(Settings::value(Settings::Client::MemoryWatchdog).toBool());
  ui->sbMemoryWatchdogLimit->setValue(Settings::value(Settings::Client::MemoryWatchdogLimitMb).toInt());
  ui->sbMemoryWatchdogLimit->setEnabled(ui->cbMemoryWatchdog->isChecked());
  ui->sbClipboardReceiveLimit->setValue(Settings::value(Settings::Client::ClipboardReceiveLimitMb).toInt());
  ui->cbForwardLogsToServer->setChecked(Settings::value(Settings::Client::ForwardLogsToServer).toBool());
  ui->cbLanguageSync->setChecked(Settings::value(Settings::Client::LanguageSync).toBool());
  ui->cbYScrollInvert->setChecked(Settings::value(Settings::Client::InvertYScroll).toBool());
  ui->sbYScrollScale->setValue(Settings::value(Settings::Client::YScrollScale).toDouble());
  ui->cbXScrollInvert->setChecked(Settings::value(Settings::Client::InvertXScroll).toBool());
  ui->sbXScrollScale->setValue(Settings::value(Settings::Client::XScrollScale).toDouble());
}

void ClientConfigDialog::resetToDefault()
{
  ui->cbDynamicConnectTime->setChecked(Settings::defaultValue(Settings::Client::DynamicConnectionRetry).toBool());
  ui->cbRestartOnWake->setChecked(Settings::defaultValue(Settings::Client::RestartOnWake).toBool());
  ui->cbMemoryWatchdog->setChecked(Settings::defaultValue(Settings::Client::MemoryWatchdog).toBool());
  ui->sbMemoryWatchdogLimit->setValue(Settings::defaultValue(Settings::Client::MemoryWatchdogLimitMb).toInt());
  ui->sbClipboardReceiveLimit->setValue(Settings::defaultValue(Settings::Client::ClipboardReceiveLimitMb).toInt());
  ui->cbForwardLogsToServer->setChecked(Settings::defaultValue(Settings::Client::ForwardLogsToServer).toBool());
  ui->cbLanguageSync->setChecked(Settings::defaultValue(Settings::Client::LanguageSync).toBool());
  ui->cbYScrollInvert->setChecked(Settings::defaultValue(Settings::Client::InvertYScroll).toBool());
  ui->sbYScrollScale->setValue(Settings::defaultValue(Settings::Client::YScrollScale).toDouble());
  ui->cbXScrollInvert->setChecked(Settings::defaultValue(Settings::Client::InvertXScroll).toBool());
  ui->sbXScrollScale->setValue(Settings::defaultValue(Settings::Client::XScrollScale).toDouble());
}

void ClientConfigDialog::save()
{
  Settings::setValue(Settings::Client::DynamicConnectionRetry, ui->cbDynamicConnectTime->isChecked());
  Settings::setValue(Settings::Client::RestartOnWake, ui->cbRestartOnWake->isChecked());
  Settings::setValue(Settings::Client::MemoryWatchdog, ui->cbMemoryWatchdog->isChecked());
  Settings::setValue(Settings::Client::MemoryWatchdogLimitMb, ui->sbMemoryWatchdogLimit->value());
  Settings::setValue(Settings::Client::ClipboardReceiveLimitMb, ui->sbClipboardReceiveLimit->value());
  Settings::setValue(Settings::Client::ForwardLogsToServer, ui->cbForwardLogsToServer->isChecked());
  Settings::setValue(Settings::Client::LanguageSync, ui->cbLanguageSync->isChecked());
  Settings::setValue(Settings::Client::InvertYScroll, ui->cbYScrollInvert->isChecked());
  Settings::setValue(Settings::Client::YScrollScale, ui->sbYScrollScale->value());
  Settings::setValue(Settings::Client::InvertXScroll, ui->cbXScrollInvert->isChecked());
  Settings::setValue(Settings::Client::XScrollScale, ui->sbXScrollScale->value());
  QDialog::accept();
}
