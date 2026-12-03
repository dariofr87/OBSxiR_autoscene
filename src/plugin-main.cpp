/*
OBSxiR_autoscene
Switches OBS scenes based on the iRacing session state.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include "iracing.hpp"
#include "rules.hpp"
#include "settings-dialog.hpp"

#include <QMainWindow>
#include <QTimer>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

static constexpr int POLL_MS = 250;
static constexpr const char *SAVE_KEY = "obsxir_autoscene";

static std::vector<Rule> g_rules;
static IRacing g_iracing;
static QTimer *g_timer = nullptr;
static SettingsDialog *g_dialog = nullptr;
// Scene of the last rule acted on. We only switch when this changes, so a manual
// scene change sticks until the iRacing state changes.
static std::string g_last_scene;

static void tick()
{
	const Focus focus = iracing_focus();
	const uint32_t state = focused_state(g_iracing.poll(), focus);
	const Rule *rule = best_rule(g_rules, state);
	const std::string scene = rule ? rule->scene : std::string();

	if (g_dialog) {
		g_dialog->set_status(QString("Focused: %1 | state: %2 | rule scene: %3")
					     .arg(focus == Focus::Sim  ? "iRacing sim"
						  : focus == Focus::UI ? "iRacing UI"
								       : "not iRacing")
					     .arg(QString::fromStdString(state_to_string(state)))
					     .arg(scene.empty() ? "(none)" : QString::fromStdString(scene)));
	}

	if (focus == Focus::None || scene == g_last_scene)
		return;
	g_last_scene = scene;
	if (scene.empty())
		return;

	obs_source_t *source = obs_get_source_by_name(scene.c_str());
	if (!source) {
		obs_log(LOG_WARNING, "scene '%s' not found", scene.c_str());
		return;
	}
	if (obs_scene_from_source(source)) {
		obs_log(LOG_INFO, "%s -> scene '%s'", state_to_string(state).c_str(), scene.c_str());
		obs_frontend_set_current_scene(source);
	}
	obs_source_release(source);
}

static void save_callback(obs_data_t *data, bool saving, void *)
{
	if (saving) {
		obs_data_t *obj = obs_data_create();
		obs_data_array_t *array = obs_data_array_create();
		for (const Rule &rule : g_rules) {
			obs_data_t *item = obs_data_create();
			obs_data_set_int(item, "conditions", rule.mask);
			obs_data_set_string(item, "scene", rule.scene.c_str());
			obs_data_array_push_back(array, item);
			obs_data_release(item);
		}
		obs_data_set_array(obj, "rules", array);
		obs_data_set_obj(data, SAVE_KEY, obj);
		obs_data_array_release(array);
		obs_data_release(obj);
		return;
	}

	g_rules.clear();
	g_last_scene.clear();
	obs_data_t *obj = obs_data_get_obj(data, SAVE_KEY);
	obs_data_array_t *array = obj ? obs_data_get_array(obj, "rules") : nullptr;
	for (size_t i = 0; array && i < obs_data_array_count(array); i++) {
		obs_data_t *item = obs_data_array_item(array, i);
		Rule rule;
		rule.mask = static_cast<uint32_t>(obs_data_get_int(item, "conditions")) & ((1u << CONDITION_COUNT) - 1);
		rule.scene = obs_data_get_string(item, "scene");
		if (rule.mask && !rule.scene.empty())
			g_rules.push_back(rule);
		obs_data_release(item);
	}
	obs_data_array_release(array);
	obs_data_release(obj);
}

static void open_settings(void *)
{
	auto *main = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	SettingsDialog dialog(main, g_rules);
	g_dialog = &dialog;
	if (dialog.exec() == QDialog::Accepted) {
		g_rules = dialog.rules();
		g_last_scene.clear();
		obs_frontend_save();
	}
	g_dialog = nullptr;
}

static void frontend_event(enum obs_frontend_event event, void *)
{
	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING && !g_timer) {
		g_timer = new QTimer();
		QObject::connect(g_timer, &QTimer::timeout, tick);
		g_timer->start(POLL_MS);
	} else if (event == OBS_FRONTEND_EVENT_EXIT && g_timer) {
		delete g_timer;
		g_timer = nullptr;
	}
}

bool obs_module_load(void)
{
	obs_frontend_add_tools_menu_item("OBSxiR AutoScene", open_settings, nullptr);
	obs_frontend_add_save_callback(save_callback, nullptr);
	obs_frontend_add_event_callback(frontend_event, nullptr);
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(frontend_event, nullptr);
	obs_frontend_remove_save_callback(save_callback, nullptr);
	obs_log(LOG_INFO, "plugin unloaded");
}
