#include "csetposition.h"
#include "cmapview.h"
#include "ui_csetposition.h"
#include "castro.h"

#define FDIV 8.

CSetPosition::CSetPosition(QWidget *parent) :
  QDialog(parent),
  ui(new Ui::CSetPosition),
  m_decimalRaValid(false),
  m_decimalDecValid(false)
{
  ui->setupUi(this);
  ui->horizontalSlider->setRange(1, (int)R2D(MAX_MAP_FOV) * FDIV);
  ui->decimalRaSpinBox->hide();
  ui->decimalDecSpinBox->hide();
  ui->negativeZeroCheckBox->setEnabled(true);

  const auto invalidateRa = [this]() { m_decimalRaValid = false; };
  const auto invalidateDec = [this]() { m_decimalDecValid = false; };
  connect(ui->spinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateRa);
  connect(ui->spinBox_2, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateRa);
  connect(ui->spinBox_3, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateRa);
  connect(ui->spinBox_5, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateDec);
  connect(ui->spinBox_4, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateDec);
  connect(ui->spinBox_6, QOverload<int>::of(&QSpinBox::valueChanged), this, invalidateDec);
  connect(ui->negativeZeroCheckBox, &QCheckBox::toggled, this, invalidateDec);
  connect(ui->spinBox_5, QOverload<int>::of(&QSpinBox::valueChanged),
          this, [this](int value) { ui->negativeZeroCheckBox->setEnabled(value == 0); });
}

///////////////////////////////////////////////////////////////////
void CSetPosition::init(double x, double y, double fov, double rot)
///////////////////////////////////////////////////////////////////
{
  m_x = x;
  m_y = y;
  m_fov = fov;
  m_roll = rot;

  ui->doubleSpinBox->setValue(R2D(rot));

  ui->horizontalSlider->setValue(ceil(R2D(fov * FDIV)));

  int v1, v2, v3;

  // ra/dec
  setSexagesimalPosition(x, y);
  ui->decimalRaSpinBox->setValue(R2D(x));
  ui->decimalDecSpinBox->setValue(R2D(y));
  m_decimalRaValid = ui->decimalCheckBox->isChecked();
  m_decimalDecValid = ui->decimalCheckBox->isChecked();

  // alt/azm
  double alt, azm;

  cAstro.convRD2AARef(x, y, &azm, &alt);

  getDMSFromRad(azm, &v1, &v2, &v3);
  ui->spinBox_7->setValue(v1);
  ui->spinBox_8->setValue(v2);
  ui->spinBox_9->setValue(v3);

  getDMSFromRad(fabs(alt), &v1, &v2, &v3);
  ui->spinBox_11->setValue(v1 * (alt >= 0 ? 1 : -1));
  ui->spinBox_10->setValue(v2);
  ui->spinBox_12->setValue(v3);

  // ecl
  double lon, lat;

  cAstro.convRD2Ecl(x, y, &lon, &lat);

  getDMSFromRad(lon, &v1, &v2, &v3);
  ui->spinBox_13->setValue(v1);
  ui->spinBox_14->setValue(v2);
  ui->spinBox_15->setValue(v3);

  getDMSFromRad(fabs(lat), &v1, &v2, &v3);
  ui->spinBox_17->setValue(v1 * (lat >= 0 ? 1 : -1));
  ui->spinBox_16->setValue(v2);
  ui->spinBox_18->setValue(v3);
}

CSetPosition::~CSetPosition()
{
  delete ui;
}

void CSetPosition::setSexagesimalPosition(double ra, double dec)
{
  int v1, v2, v3;
  getHMSFromRad(ra / 15., &v1, &v2, &v3);
  ui->spinBox->setValue(v1);
  ui->spinBox_2->setValue(v2);
  ui->spinBox_3->setValue(v3);

  getDMSFromRad(fabs(dec), &v1, &v2, &v3);
  ui->spinBox_5->setValue(dec < 0 ? -v1 : v1);
  ui->spinBox_4->setValue(v2);
  ui->spinBox_6->setValue(v3);
  ui->negativeZeroCheckBox->setChecked(dec < 0 && v1 == 0);
  ui->negativeZeroCheckBox->setEnabled(v1 == 0);
}

double CSetPosition::sexagesimalRa() const
{
  return HMS2RAD(ui->spinBox->value(), ui->spinBox_2->value(), ui->spinBox_3->value());
}

double CSetPosition::sexagesimalDec() const
{
  const int degrees = ui->spinBox_5->value();
  const double dec = DMS2RAD(abs(degrees), ui->spinBox_4->value(), ui->spinBox_6->value());
  return degrees < 0 || (degrees == 0 && ui->negativeZeroCheckBox->isChecked()) ? -dec : dec;
}

void CSetPosition::on_decimalCheckBox_toggled(bool checked)
{
  if (checked)
  {
    if (!m_decimalRaValid)
      ui->decimalRaSpinBox->setValue(R2D(sexagesimalRa()));
    if (!m_decimalDecValid)
      ui->decimalDecSpinBox->setValue(R2D(sexagesimalDec()));
  }
  else
  {
    setSexagesimalPosition(D2R(ui->decimalRaSpinBox->value()), D2R(ui->decimalDecSpinBox->value()));
    m_decimalRaValid = true;
    m_decimalDecValid = true;
  }

  ui->decimalRaSpinBox->setVisible(checked);
  ui->decimalDecSpinBox->setVisible(checked);
  ui->negativeZeroCheckBox->setVisible(!checked);
  ui->spinBox->setVisible(!checked);
  ui->spinBox_2->setVisible(!checked);
  ui->spinBox_3->setVisible(!checked);
  ui->spinBox_5->setVisible(!checked);
  ui->spinBox_4->setVisible(!checked);
  ui->spinBox_6->setVisible(!checked);
  ui->label_3->setVisible(!checked);
  ui->label_4->setVisible(!checked);
  ui->label_5->setVisible(!checked);
  ui->label_6->setVisible(!checked);
  ui->label_7->setVisible(!checked);
  ui->label_9->setVisible(!checked);
}

void CSetPosition::changeEvent(QEvent *e)
{
  QDialog::changeEvent(e);
  switch (e->type()) {
  case QEvent::LanguageChange:
    ui->retranslateUi(this);
    break;
  default:
    break;
  }
}

//////////////////////////////////////////////////////////////
void CSetPosition::on_horizontalSlider_valueChanged(int value)
//////////////////////////////////////////////////////////////
{
  double val = D2R((double)value) / FDIV;

  ui->label->setText(tr("FOV : ") + getStrDeg(val));
}


//////////////////////////
void CSetPosition::check()
//////////////////////////
{
  if (ui->spinBox_5->value() == 90 || ui->spinBox_5->value() == -90)
  {
    ui->spinBox_4->setValue(0);
    ui->spinBox_6->setValue(0);
  }

  if (ui->spinBox_11->value() == 90 || ui->spinBox_11->value() == -90)
  {
    ui->spinBox_10->setValue(0);
    ui->spinBox_12->setValue(0);
  }
}


//////////////////////////////////////////
// on OK
void CSetPosition::on_pushButton_clicked()
//////////////////////////////////////////
{
  double ra, dec;

  if (ui->tabWidget->currentIndex() == 0)
  { // RA/DEC
    ra = ui->decimalCheckBox->isChecked() || m_decimalRaValid
        ? D2R(ui->decimalRaSpinBox->value() == 360 ? 0 : ui->decimalRaSpinBox->value())
        : sexagesimalRa();
    dec = ui->decimalCheckBox->isChecked() || m_decimalDecValid
        ? D2R(ui->decimalDecSpinBox->value()) : sexagesimalDec();

    m_x = ra;
    m_y = dec;
  }
  else
  if (ui->tabWidget->currentIndex() == 1)
  { // Alt/Azm
    double alt, azm;

    azm = DMS2RAD(ui->spinBox_7->value(), ui->spinBox_8->value(), ui->spinBox_9->value());
    alt = DMS2RAD(abs(ui->spinBox_11->value()), ui->spinBox_10->value(), ui->spinBox_12->value());
    if (ui->spinBox_11->value() < 0)
      alt = -alt;

    cAstro.convAA2RDRef(azm, alt, &ra, &dec);

    m_x = ra;
    m_y = dec;
  }
  else
  if (ui->tabWidget->currentIndex() == 2)
  { // ecl.
    double lon, lat;

    lon = DMS2RAD(ui->spinBox_13->value(), ui->spinBox_14->value(), ui->spinBox_15->value());
    lat = DMS2RAD(abs(ui->spinBox_17->value()), ui->spinBox_16->value(), ui->spinBox_18->value());
    if (ui->spinBox_17->value() < 0)
      lat = -lat;

    cAstro.convEcl2RD(lon, lat, &ra, &dec);

    m_x = ra;
    m_y = dec;
  }

  if (ui->checkBox->isChecked())
    m_fov = CM_UNDEF;
  else
    m_fov = D2R(ui->horizontalSlider->value() / FDIV);

  m_roll = D2R(ui->doubleSpinBox->value());

  done(DL_OK);
}

void CSetPosition::on_pushButton_2_clicked()
{
  done(DL_CANCEL);
}

void CSetPosition::on_checkBox_toggled(bool checked)
{
  ui->horizontalSlider->setEnabled(!checked);
}
