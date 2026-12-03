#pragma once

#include "rules.hpp"

#include <QDialog>

class QLabel;
class QTableWidget;

// Rule editor: one row per rule, a checkbox per condition, and the target scene.
class SettingsDialog : public QDialog {
public:
	SettingsDialog(QWidget *parent, const std::vector<Rule> &rules);

	std::vector<Rule> rules() const;
	void set_status(const QString &text);

private:
	void add_row(const Rule &rule);

	QTableWidget *table_;
	QLabel *status_;
};
