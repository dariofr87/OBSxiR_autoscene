#include "settings-dialog.hpp"

#include <obs-frontend-api.h>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

static constexpr int SCENE_COLUMN = CONDITION_COUNT;

SettingsDialog::SettingsDialog(QWidget *parent, const std::vector<Rule> &rules) : QDialog(parent)
{
	setWindowTitle("OBSxiR AutoScene");
	resize(900, 400);

	auto *help = new QLabel("Each row is a rule. Tick every iRacing state that must be active at the same time, "
				"then pick the scene.\nWhen several rules match, the one with the most ticked states "
				"(not counting In iRacing) "
				"wins. Scenes only change while an iRacing window has focus.",
				this);
	help->setWordWrap(true);

	table_ = new QTableWidget(0, CONDITION_COUNT + 1, this);
	QStringList headers;
	for (const char *name : CONDITION_NAMES)
		headers << name;
	headers << "Scene";
	table_->setHorizontalHeaderLabels(headers);
	table_->horizontalHeader()->setSectionResizeMode(SCENE_COLUMN, QHeaderView::Stretch);
	table_->setSelectionBehavior(QAbstractItemView::SelectRows);

	for (const Rule &rule : rules)
		add_row(rule);

	auto *add = new QPushButton("Add rule", this);
	auto *remove = new QPushButton("Remove selected", this);
	connect(add, &QPushButton::clicked, this, [this]() { add_row(Rule{}); });
	connect(remove, &QPushButton::clicked, this, [this]() {
		std::vector<int> rows;
		for (const QModelIndex &index : table_->selectionModel()->selectedRows())
			rows.push_back(index.row());
		std::sort(rows.rbegin(), rows.rend()); // remove bottom-up so indexes stay valid
		for (int row : rows)
			table_->removeRow(row);
	});

	status_ = new QLabel(this);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto *row_buttons = new QHBoxLayout();
	row_buttons->addWidget(add);
	row_buttons->addWidget(remove);
	row_buttons->addStretch();

	auto *layout = new QVBoxLayout(this);
	layout->addWidget(help);
	layout->addWidget(table_);
	layout->addLayout(row_buttons);
	layout->addWidget(status_);
	layout->addWidget(buttons);
}

void SettingsDialog::add_row(const Rule &rule)
{
	const int row = table_->rowCount();
	table_->insertRow(row);

	for (int i = 0; i < CONDITION_COUNT; i++) {
		auto *item = new QTableWidgetItem();
		item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
		item->setCheckState(rule.mask & (1u << i) ? Qt::Checked : Qt::Unchecked);
		table_->setItem(row, i, item);
	}

	auto *scenes = new QComboBox(table_);
	char **names = obs_frontend_get_scene_names();
	for (char **name = names; name && *name; name++)
		scenes->addItem(QString::fromUtf8(*name));
	bfree(names);

	// Keep a saved scene that no longer exists visible instead of silently changing it.
	const QString saved = QString::fromStdString(rule.scene);
	if (!saved.isEmpty() && scenes->findText(saved) < 0)
		scenes->addItem(saved);
	if (!saved.isEmpty())
		scenes->setCurrentText(saved);

	table_->setCellWidget(row, SCENE_COLUMN, scenes);
}

std::vector<Rule> SettingsDialog::rules() const
{
	std::vector<Rule> out;
	for (int row = 0; row < table_->rowCount(); row++) {
		Rule rule;
		for (int i = 0; i < CONDITION_COUNT; i++) {
			if (table_->item(row, i)->checkState() == Qt::Checked)
				rule.mask |= 1u << i;
		}
		rule.scene =
			static_cast<QComboBox *>(table_->cellWidget(row, SCENE_COLUMN))->currentText().toStdString();
		if (rule.mask && !rule.scene.empty())
			out.push_back(rule);
	}
	return out;
}

void SettingsDialog::set_status(const QString &text)
{
	status_->setText(text);
}
