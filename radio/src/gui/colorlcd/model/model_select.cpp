/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "model_select.h"

#include "edgetx.h"
#include "model_templates.h"
#include "standalone_lua.h"
#include "etx_lv_theme.h"
#include "view_main.h"
#include "view_channels.h"
#include "screen_setup.h"

inline tmr10ms_t getTicks() { return g_tmr10ms; }

struct ModelButtonLayout {
  uint16_t width;
  uint16_t height;
  bool hasImage;
  uint16_t font;
  uint16_t columns;
};

// The number of tiles depends on the space, and their size on the number, so
// whole rows and columns fill the page on every screen.
static constexpr int tileCount(coord_t space, coord_t minSize)
{
  return (space + ModelLabelsWindow::DRAWER_GAP) / (minSize + ModelLabelsWindow::DRAWER_GAP);
}

static constexpr uint16_t tileSize(coord_t space, int count)
{
  return (space - ModelLabelsWindow::DRAWER_GAP * (count - 1)) / count;
}

static constexpr ModelButtonLayout tileLayout(coord_t minW, coord_t minH, bool hasImage, uint16_t font)
{
  int cols = tileCount(ModelLabelsWindow::DRAWER_W, minW);
  int rows = tileCount(ModelLabelsWindow::DRAWER_H, minH);
  return {tileSize(ModelLabelsWindow::DRAWER_W, cols), tileSize(ModelLabelsWindow::DRAWER_H, rows),
          hasImage, font, (uint16_t)cols};
}

ModelButtonLayout modelLayouts[] = {
    tileLayout(LAYOUT_SCALE(130), LAYOUT_SCALE(82), true, FONT(STD)),
    tileLayout(LAYOUT_SCALE(92), LAYOUT_SCALE(56), true, FONT(XS)),
    tileLayout(LAYOUT_SCALE(140), LAYOUT_SCALE(32), false, FONT(STD)),
    tileLayout(ModelLabelsWindow::DRAWER_W, LAYOUT_SCALE(32), false, FONT(STD)),
};

static constexpr coord_t TILE_GAP = ModelLabelsWindow::DRAWER_GAP;

class ModelButton : public Button
{
 public:
  ModelButton(Window *parent, const rect_t &rect, ModelCell *modelCell,
              std::function<void()> setSelected, uint8_t layout) :
      Button(parent, rect),
      layout(layout),
      modelCell(modelCell),
      m_setSelected(std::move(setSelected))
  {
    padAll(PAD_ZERO);

    lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    delayLoad();
  }

  void addDetails()
  {
    coord_t w = width() - PAD_SMALL * 2;

    LcdFlags font = modelLayouts[layout].font;
    if ((getTextWidth(modelCell->modelName, 0, font) > w))
      font = (font == FONT(STD)) ? FONT(XS) : FONT(XXS);

    // Picture, or a plane icon, with the name below it
    coord_t nameH = getFontHeight(font);
    coord_t nameY = (height() - PAD_BORDER * 2 - nameH) / 2;
    if (modelLayouts[layout].hasImage) {
      nameY = height() - PAD_BORDER * 2 - nameH - 1;
      imageH = nameY - PAD_SMALL;
      noImage = new StaticIcon(this, 0, 0, ICON_MODEL, COLOR_THEME_SECONDARY1_INDEX);
      noImage->center(width() - PAD_BORDER * 2, nameY + PAD_TINY);
    }
    modelName = new StaticText(this, {PAD_TINY, nameY, w, nameH}, modelCell->modelName,
                               COLOR_THEME_PRIMARY1_INDEX,
                               modelLayouts[layout].hasImage ? (CENTERED | font) : font);
    if (!modelLayouts[layout].hasImage) modelName->padLeft(PAD_SMALL);
    lv_label_set_long_mode(modelName->getLvObj(), LV_LABEL_LONG_DOT);

    checkEvents();

    lv_obj_update_layout(lvobj);
  }

  void delayedInit() override
  {
    addDetails();
  }

  const char *modelFilename() { return modelCell->modelFilename; }
  ModelCell *getModelCell() const { return modelCell; }

  void setFocused()
  {
    if (!lv_obj_has_state(lvobj, LV_STATE_FOCUSED)) {
      lv_group_focus_obj(lvobj);
    } else {
      if (m_setSelected) m_setSelected();
    }
  }

  bool loadImage()
  {
    if (loaded && !imgLoaded) {
      imgLoaded = true;

      coord_t w = width() - PAD_SMALL * 2;
      coord_t h = imageH;

      if (modelLayouts[layout].hasImage) {
        if (modelCell->modelBitmap[0]) {
          GET_FILENAME(filename, BITMAPS_PATH, modelCell->modelBitmap, "");
          auto bitmap = new StaticBitmap(this, {PAD_TINY, PAD_TINY, w, h}, filename);
          lv_obj_move_background(bitmap->getLvObj());
          bitmap->show(bitmap->hasImage());
          if (bitmap->hasImage()) {
            if (noImage) noImage->hide();
            return true;
          }
        }
      }

      return false;
    }

    return false;
  }

  bool isModel(ModelCell* cell) { return cell == modelCell; }

 protected:
  bool imgLoaded = false;
  uint8_t layout;
  ModelCell *modelCell;
  StaticText* modelName = nullptr;
  StaticIcon* noImage = nullptr;
  coord_t imageH = 0;

  std::function<void()> m_setSelected = nullptr;

  void showNoImgMsg()
  {
    coord_t w = width() - PAD_SMALL * 2;
    coord_t h = height() - PAD_SMALL * 2;
    std::string errorMsg = "(";
    errorMsg += STR_NO_PICTURE;
    errorMsg += ")";
    LcdFlags font = (modelLayouts[layout].font == FONT(STD)) ? FONT(XS) : FONT(XXS);
    new StaticText(this, {PAD_TINY, h / 2, w, getFontHeight(font)}, errorMsg,
                  COLOR_THEME_SECONDARY1_INDEX, CENTERED | font);
  }

  void checkEvents() override
  {
    bool chk = (modelCell == modelslist.getCurrentModel());
    if (chk != checked()) {
      check(chk);
      if (chk)
        lv_obj_add_state(modelName->getLvObj(), LV_STATE_USER_1);
      else
        lv_obj_clear_state(modelName->getLvObj(), LV_STATE_USER_1);
    }
  }

  void onClicked() override
  {
    setFocused();
    ButtonBase::onClicked();
    if (m_setSelected) m_setSelected();
  }
};

//-----------------------------------------------------------------------------

class ModelsPageBody : public Window
{
 public:
  ModelsPageBody(Window *parent, const rect_t &rect) : Window(parent, rect)
  {
    lv_obj_set_style_pad_all(lvobj, ModelLabelsWindow::DRAWER_PAD, LV_PART_MAIN);
    lv_obj_add_event_cb(lvobj, onScrollEnd, LV_EVENT_SCROLL_END, this);
  }

  static coord_t rowHeight()
  {
    return modelLayouts[g_eeGeneral.modelSelectLayout].height + TILE_GAP;
  }

  // Settle on whole rows, so no tile is cut off
  static void onScrollEnd(lv_event_t* e)
  {
    auto self = (ModelsPageBody*)lv_event_get_user_data(e);
    coord_t y = lv_obj_get_scroll_y(self->lvobj);
    coord_t row = (y + rowHeight() / 2) / rowHeight() * rowHeight();
    if (y != row) lv_obj_scroll_to_y(self->lvobj, row, LV_ANIM_OFF);
  }

  bool hasMore(bool up) const
  {
    return (up ? lv_obj_get_scroll_y(lvobj) : lv_obj_get_scroll_bottom(lvobj)) > PAD_SMALL;
  }

  void pageMove(bool up)
  {
    coord_t page = (ModelLabelsWindow::DRAWER_H + TILE_GAP) / rowHeight() * rowHeight();
    lv_obj_scroll_by_bounded(lvobj, 0, up ? page : -page, LV_ANIM_OFF);
  }

#if LANDSCAPE
  // The space around the tiles goes to the arrow, or is split between them if
  // there is more in both directions
  void placeTiles()
  {
    constexpr coord_t space = ModelLabelsWindow::MDLS_Y + ModelLabelsWindow::FOOTER_H;
    coord_t y = !hasMore(true) ? ModelLabelsWindow::MDLS_Y
                : hasMore(false) ? space / 2 : ModelLabelsWindow::FOOTER_H;
    if (y != top()) setTop(y);
  }
#else
  void placeTiles() {}
#endif

  void update()
  {
    for (auto b : modelButtons) {
      b->hide();
      lv_group_remove_obj(b->getLvObj());
    }

    ModelsVector models;
    if (selectedLabels.size()) {
      models = modelslabels.getModelsInLabels(selectedLabels);
    } else {
      models = modelslabels.getAllModels();
    }

    // Used to work out which button to set focus to.
    // Priority -
    //     current active model
    //     previously selected model
    //     first model in the list
    ModelButton *firstButton = nullptr;
    ModelButton *focusedButton = nullptr;

    int n = 0;
    int cols = modelLayouts[g_eeGeneral.modelSelectLayout].columns;
    coord_t w = modelLayouts[g_eeGeneral.modelSelectLayout].width;
    coord_t h = modelLayouts[g_eeGeneral.modelSelectLayout].height;

    // Exactly whole rows, so nothing of the next row shows
    constexpr coord_t space = ModelLabelsWindow::DRAWER_H + TILE_GAP;
    setHeight(space / (h + TILE_GAP) * (h + TILE_GAP) - TILE_GAP + ModelLabelsWindow::DRAWER_PAD * 2);

    for (auto &model : models) {
      coord_t x = (n % cols) * (w + TILE_GAP);
      coord_t y = (n / cols) * (h + TILE_GAP);
      n += 1;

      ModelButton* button = nullptr;
      for (auto b : modelButtons)
        if (b->isModel(model)) {
          button = b;
          break;
        }
      if (button) {
        button->setPos(x, y);
        button->show();
        lv_group_add_obj(lv_group_get_default(), button->getLvObj());
      } else {
        button = new ModelButton(
            this, {x, y, w, h}, model, [=]() { focusedModel = model; },
            g_eeGeneral.modelSelectLayout);
        modelButtons.push_back(button);
      }

      if (!firstButton) firstButton = button;
      if (model == modelslist.getCurrentModel()) focusedButton = button;
      if (model == focusedModel && !focusedButton) focusedButton = button;

      // Press Handler for Models
      button->setPressHandler([=]() -> uint8_t {
        if (model == focusedModel) {
          if (g_eeGeneral.modelQuickSelect)
            selectModel(model);
          else
            openMenu();
        } else {
          focusedModel = model;
        }
        return model == modelslist.getCurrentModel();
      });

      // Long Press Handler for Models
      button->setLongPressHandler([=]() -> uint8_t {
        if (model != focusedModel) {
          button->setFocused();
          focusedModel = model;
        }
        openMenu();
        return model == modelslist.getCurrentModel();
      });
    }

    if (!focusedButton) focusedButton = firstButton;

    if (focusedButton) {
      focusedButton->setFocused();
      focusedModel = focusedButton->getModelCell();
    }
  }

  void clearButtons()
  {
    modelButtons.clear();
    clear();
  }

  void reload()
  {
    clearButtons();
    update();
  }

  void setLabels(LabelsVector labels)
  {
    selectedLabels = labels;
    update();
  }

  inline void setSortOrder(ModelsSortBy sortOrder)
  {
    modelslabels.setSortOrder(sortOrder);
    update();
  }

  ModelsSortBy getSortOrder() const { return modelslabels.sortOrder(); }

  void setLblRefreshFunc(std::function<void()> fnc)
  {
    refreshLabels = std::move(fnc);
  }

 protected:
  ModelsSortBy _sortOrder;
  bool isDirty = false;
  bool refresh = false;
  std::string selectedLabel;
  LabelsVector selectedLabels;
  ModelCell *focusedModel = nullptr;
  std::vector<ModelButton*> modelButtons;
  std::function<void()> refreshLabels = nullptr;

  void checkEvents() override
  {
    placeTiles();
    for (auto c : children) {
      if (((ModelButton*)c)->loadImage()) {
        return;
      }
    }
  }

  void openMenu()
  {
    Menu *menu = new Menu();
    menu->setTitle(focusedModel->modelName);
    if (g_eeGeneral.modelQuickSelect ||
        focusedModel != modelslist.getCurrentModel()) {
      menu->addLine(STR_SELECT_MODEL, [=]() { selectModel(focusedModel); });
    }
    menu->addLine(STR_DUPLICATE_MODEL, [=]() { duplicateModel(focusedModel); });
    menu->addLine(STR_LABEL_MODEL, [=]() { editLabels(focusedModel); });
    menu->addLine(STR_SAVE_TEMPLATE, [=]() { saveAsTemplate(focusedModel); });
    if (focusedModel != modelslist.getCurrentModel()) {
      menu->addLine(STR_DELETE_MODEL, [=]() { deleteModel(focusedModel); });
    }
  }

  void selectModel(ModelCell *model)
  {
    // Don't need to check connection to receiver if re-selecting the active
    // model
    if (model != modelslist.getCurrentModel()) {
      bool modelConnected =
          TELEMETRY_STREAMING() && !g_eeGeneral.disableRssiPoweroffAlarm;
      if (modelConnected) {
        AUDIO_ERROR_MESSAGE(AU_MODEL_STILL_POWERED);
        if (!confirmationDialog(STR_MODEL_STILL_POWERED, nullptr, false, []() {
              tmr10ms_t startTime = getTicks();
              while (!TELEMETRY_STREAMING()) {
                if (getTicks() - startTime > TELEMETRY_CHECK_DELAY10ms) break;
              }
              return !TELEMETRY_STREAMING() ||
                     g_eeGeneral.disableRssiPoweroffAlarm;
            })) {
          return;  // stop if connected but not confirmed
        }
      }
    }

    // Exit to main view
    auto w = Layer::back();
    if (w) w->onCancel();

    // Skip reloading model if re-selecting the active model
    if (model != modelslist.getCurrentModel()) {
      // store changes (if any) and load selected model
      storageFlushCurrentModel();
      storageCheck(true);
      memcpy(g_eeGeneral.currModelFilename, model->modelFilename,
             LEN_MODEL_FILENAME);

      // Pause widget refresh
      MainWindow::instance()->enableWidgetRefresh(false);

      // Delete old main view layout and top bar widgets: loadModel() can
      // re-enter the UI refresh loop (throttle / switch warnings spin
      // MainWindow::run()) while g_model is being reset, and a surviving
      // widget would then read torn-down persistent data.
      LayoutFactory::deleteCustomScreens();
      LayoutFactory::deleteTopBarWidgets();

      loadModel(g_eeGeneral.currModelFilename, true);
      modelslist.setCurrentModel(model);

      // Load new main view layout
      LayoutFactory::loadCustomScreens();

      // Enable widget refresh
      MainWindow::instance()->enableWidgetRefresh(true);

      storageDirty(EE_GENERAL);
      storageCheck(true);
    }
  }

  void duplicateModel(ModelCell *model)
  {
    new ConfirmDialog(
        STR_DUPLICATE_MODEL,
        std::string(model->modelName, sizeof(model->modelName)).c_str(), [=] {
          storageFlushCurrentModel();
          storageCheck(true);

          char duplicatedFilename[LEN_MODEL_FILENAME + 1];
          memcpy(duplicatedFilename, model->modelFilename,
                 sizeof(duplicatedFilename));
          if (findNextFileIndex(duplicatedFilename, LEN_MODEL_FILENAME,
                                MODELS_PATH)) {
            sdCopyFile(model->modelFilename, MODELS_PATH, duplicatedFilename,
                       MODELS_PATH);
            // Make a new model which is a copy of the selected one, set the
            // same labels
            auto new_model =
                modelslist.addModel(duplicatedFilename, true, model);
            for (const auto &lbl : modelslabels.getLabelsByModel(model)) {
              modelslabels.addLabelToModel(lbl, new_model);
            }
            update();
          } else {
            TRACE("ModelsListError: Invalid File");
          }
        });
  }

  void deleteModel(ModelCell *model)
  {
    new ConfirmDialog(
        STR_DELETE_MODEL,
        std::string(model->modelName, sizeof(model->modelName)).c_str(), [=] {
          modelslist.removeModel(model);
          if (refreshLabels != nullptr) refreshLabels();

          update();
        });
  }

  void editLabels(ModelCell *model)
  {
    auto labels = modelslabels.getLabels();

    // dont display menu if there will be no labels
    if (labels.size()) {
      auto menu = new Menu(true);
      menu->setTitle(model->modelName);
      menu->setCloseHandler([=]() {
        if (isDirty) {
          isDirty = false;
          update();
        }
      });

      for (auto &label : modelslabels.getLabels()) {
        menu->addLineBuffered(
            label,
            [=]() {
              if (!modelslabels.isLabelSelected(label, model))
                modelslabels.addLabelToModel(label, model, true);
              else
                modelslabels.removeLabelFromModel(label, model, true);
              isDirty = true;
              if (refreshLabels != nullptr) refreshLabels();
            },
            [=]() { return modelslabels.isLabelSelected(label, model); });
      }
      menu->updateLines();
    }
  }

  void saveAsTemplate(ModelCell *model)
  {
    new ConfirmDialog(
        STR_SAVE_TEMPLATE,
        std::string(model->modelName, sizeof(model->modelName)).c_str(), [=] {
          storageDirty(EE_MODEL);
          storageCheck(true);
          constexpr size_t size = sizeof(model->modelName) + sizeof(YAML_EXT);
          char modelName[size];
          snprintf(modelName, size, "%s%s", model->modelName, YAML_EXT);
          char templatePath[FF_MAX_LFN];
          sdCheckAndCreateDirectory(TEMPLATES_PATH);
          const char* persFolder = nullptr;
          if (isFileAvailable(PERS_TEMPL_PATH)) {
            persFolder = PERS_TEMPL_PATH;
          } else if (isFileAvailable(PERS_TEMPL_PATH_OLD)) {
            persFolder = PERS_TEMPL_PATH_OLD;
          } else {
            persFolder = PERS_TEMPL_PATH;
            sdCheckAndCreateDirectory(PERS_TEMPL_PATH);
          }
          snprintf(templatePath, FF_MAX_LFN, "%s%c%s", persFolder, '/',
                   modelName);
          if (isFileAvailable(templatePath)) {
            new ConfirmDialog(STR_FILE_EXISTS, STR_ASK_OVERWRITE, [=] {
              sdCopyFile(model->modelFilename, MODELS_PATH, modelName,
                         persFolder);
            });
          } else {
            sdCopyFile(model->modelFilename, MODELS_PATH, modelName,
                       persFolder);
          }
        });
  }
};

//-----------------------------------------------------------------------------

#if LANDSCAPE
// Give a button on the header bar the look of the other tiles there
static void styleHeaderButton(ButtonBase* btn)
{
  auto obj = btn->getLvObj();
  etx_obj_add_style(obj, styles->border_transparent, LV_PART_MAIN);
  etx_header_tile(obj);
  etx_txt_color(obj, COLOR_THEME_QM_FG_INDEX);
  etx_txt_color(obj, COLOR_THEME_QM_BG_INDEX, LV_STATE_CHECKED);
}
#endif

class ModelLayoutButton : public IconButton
{
 public:
  ModelLayoutButton(Window *parent, coord_t x, coord_t y, uint8_t layout,
                    std::function<uint8_t(void)> pressHandler) :
      IconButton(parent, (EdgeTxIcon)(ICON_MODEL_GRID_LARGE + layout), x, y,
                 pressHandler),
      layout(layout)
  {
#if LANDSCAPE
    setWidth(EdgeTxStyles::HEADER_TILE);
    setHeight(EdgeTxStyles::HEADER_TILE);
    styleHeaderButton(this);
    iconImage->setColor(COLOR_THEME_QM_FG_INDEX);
#endif
    centerIcon();
  }

  uint8_t getLayout() const { return layout; }

  void setLayout(uint8_t newLayout)
  {
    layout = newLayout;
    setIcon((EdgeTxIcon)(ICON_MODEL_GRID_LARGE + layout));
    centerIcon();
  }

 protected:
  void centerIcon()
  {
#if LANDSCAPE
    iconImage->shrink(80);  // same as the tab icons
#endif
    iconImage->center(width() - PAD_BORDER * 2, height() - PAD_BORDER * 2);
  }

  uint8_t layout = 0;
};

//-----------------------------------------------------------------------------

// Shows the active label filter, highlighted while models are filtered
class LabelFilterButton : public TextButton
{
 public:
  LabelFilterButton(Window* parent, const rect_t& rect, std::function<void()> open) :
      TextButton(parent, rect, "", [=]() -> uint8_t {
        open();
        return modelslabels.filteredLabels().size() > 0;
      })
  {
    setWrap();
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_height(label, getFontHeight(FONT(STD)));
#if LANDSCAPE
    styleHeaderButton(this);
#endif
  }

  void update(const std::string& text)
  {
    setText(text);
    check(modelslabels.filteredLabels().size() > 0);
  }
};

// Arrows while there are more models: below and above the tiles, or next to
// each other in the footer on portrait screens
class DrawerArrow : public ButtonBase
{
 public:
  DrawerArrow(Window* parent, const rect_t& rect, ModelsPageBody* drawer, bool up) :
      ButtonBase(parent, rect, [=]() -> uint8_t {
        drawer->pageMove(up);
        return 0;
      }, window_create),
      drawer(drawer), up(up)
  {
    auto arrow = etx_label_create(lvobj);
    etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
    lv_label_set_text(arrow, up ? LV_SYMBOL_UP : LV_SYMBOL_DOWN);
    lv_obj_center(arrow);
    hide();
  }

  void checkEvents() override
  {
#if LANDSCAPE
    coord_t y = up ? 0 : drawer->bottom();
    coord_t h = up ? drawer->top() : ModelLabelsWindow::MDLS_Y + ModelLabelsWindow::FOOTER_H - drawer->top();
    if (y != top()) setTop(y);
    if (h != height()) setHeight(h);
#endif
    show(drawer->hasMore(up));
    ButtonBase::checkEvents();
  }

 protected:
  ModelsPageBody* drawer;
  bool up;
};

// Drops down from the filter button: label list and sort order
class LabelPanel : public ModalWindow
{
 public:
  LabelPanel(ModelLabelsWindow* page) : ModalWindow(true), page(page) {}

  void onCancel() override { deleteLater(); }

#if defined(HARDWARE_KEYS)
  void onEvent(event_t event) override
  {
    // Page keys step through the labels, as they do on the page itself
    if (event == EVT_KEY_BREAK(KEY_PAGEDN))
      page->onPressPG(true);
    else if (event == EVT_KEY_BREAK(KEY_PAGEUP))
      page->onPressPG(false);
  }
#endif

 protected:
  ModelLabelsWindow* page;
};

//-----------------------------------------------------------------------------

ModelLabelsWindow::ModelLabelsWindow() : Page(ICON_MODEL_SELECT, PAD_ZERO, true)
{
  QuickMenu::setCurrentPage(QM_MANAGE_MODELS);

  setTitle();
#if LANDSCAPE
  buildButtons(header);
#else
  buildButtons(body);
#endif
  buildBody(body);


  enableRefresh();
}

#if defined(HARDWARE_KEYS)
void ModelLabelsWindow::onLongPressSYS()
{
  onCancel();
  Page::onLongPressSYS();
}
void ModelLabelsWindow::onPressMDL()
{
  onCancel();
  Page::onPressMDL();
}
void ModelLabelsWindow::onPressTELE()
{
  onCancel();
  Page::onPressTELE();
}
void ModelLabelsWindow::onLongPressTELE()
{
  onCancel();
  Page::onLongPressTELE();
}
void ModelLabelsWindow::onPressPG(bool isNext)
{
  if (!lblselector) {
    // Label panel closed: step through "all models" and each label
    int count = getLabels().size() + 1;
    auto filter = modelslabels.filteredLabels();
    int step = 0;
    if (filter.size()) step = (isNext ? *filter.rbegin() : *filter.begin()) + 1;
    step = (step + (isNext ? 1 : count - 1)) % count;
    std::set<uint32_t> newset;
    if (step > 0) newset.insert(step - 1);
    updateFilteredLabels(newset);
    return;
  }

  int rowcount = lblselector->getRowCount();
  std::set<uint32_t> sellist;
  int select = -1;

  if (g_eeGeneral.labelSingleSelect) {
    select = lblselector->getActiveItem();
  } else {
    std::set<uint32_t> sel = lblselector->getSelection();
    if (sel.size()) {
      if (isNext)
        select = *sel.rbegin();
      else
        select = *sel.begin();
    }
  }

  if (isNext) {
    select = (select + 1) % rowcount;
  } else {
    select = select - 1;
    if (select < 0)
      select = rowcount - 1;
  }

  if (g_eeGeneral.labelSingleSelect)
    lblselector->setActiveItem(select);

  if (select >= 0)
    sellist.insert(select);
  lblselector->setSelected(sellist);  // Check the items
  lblselector->setSelected(select, true); // Causes the list to scroll

  updateFilteredLabels(sellist);      // Update the models
}
void ModelLabelsWindow::onPressPGUP() { onPressPG(false); }
void ModelLabelsWindow::onPressPGDN() { onPressPG(true); }
#endif

void ModelLabelsWindow::newModel()
{
  // Save current
  storageFlushCurrentModel();
  storageCheck(true);

  new SelectTemplateFolder([=](std::string folder, std::string name) {
    // Create a new blank ModelCell and activate it first, createmodel() will
    // modify the model in memory.
    auto newCell = modelslist.addModel("", false);
    modelslist.setCurrentModel(newCell);

    // Make the new model
    createModel();

    // Close Window
    auto w = Layer::back();
    if (w) w->onCancel();

    // Check for not 'Blank Model'
    if (name.size() > 0) {
      static constexpr size_t LEN_BUFFER =
          sizeof(TEMPLATES_PATH) + 2 * TEXT_FILENAME_MAXLEN + 1;

      char path[LEN_BUFFER + 1];
      snprintf(path, LEN_BUFFER, "%s/%s", TEMPLATES_PATH, folder.c_str());

      // Read model template
      LayoutFactory::deleteCustomScreens();
      LayoutFactory::deleteTopBarWidgets();
      loadModel((name + YAML_EXT).c_str(), false, path);
      storageFlushCurrentModel();
      storageCheck(true);

      // Update the current cell's data
      modelslist.updateCurrentModelCell();

#if defined(LUA)
      // If there is a wizard Lua script, fire it up
      int len = strlen(path);
      snprintf(path + len, LEN_BUFFER - len, "/%s%s", name.c_str(), SCRIPT_EXT);
      if (f_stat(path, 0) == FR_OK) {
        luaExecStandalone(path);
      }
#endif
    } else {
      LayoutFactory::loadDefaultLayout();
    }

    // Main view layout
    LayoutFactory::loadCustomScreens();

#if defined(USBJ_EX) && defined(STM32) && !defined(SIMU)
    onUSBJoystickModelChanged();
#endif
  });
}

void ModelLabelsWindow::newLabel()
{
  tmpLabel[0] = '\0';
  new LabelDialog(tmpLabel, LABEL_LENGTH, STR_ENTER_LABEL, [=](std::string label) {
    int newlabindex = modelslabels.addLabel(label);
    if (newlabindex >= 0) {
      labelRefreshRequest();
    }
  });
}

void ModelLabelsWindow::buildButtons(Window *window)
{
  filterButton = new LabelFilterButton(
      window, {FILTER_BTN_X, BTN_Y, FILTER_BTN_W, BTN_H},
      [=]() { openLabelPanel(); });

  mdlLayout = new ModelLayoutButton(window, LAYOUT_BTN_X, BTN_Y, g_eeGeneral.modelSelectLayout, [=]() {
    uint8_t l = mdlLayout->getLayout();
    l = (l + 1) & 3;
    mdlLayout->setLayout(l);
    g_eeGeneral.modelSelectLayout = l;
    storageDirty(EE_GENERAL);
    mdlselector->reload();
    return 0;
  });

  // new model button
  auto newBtn = new TextButton(window, {NEW_BTN_X, BTN_Y, NEW_BTN_W, BTN_H}, STR_NEW, [=]() {
    auto menu = new Menu();
    menu->setTitle(STR_CREATE_NEW);
    menu->addLine(STR_NEW_MODEL, [=]() { newModel(); });
    menu->addLine(STR_NEW_LABEL, [=]() { newLabel(); });
    return 0;
  });
#if LANDSCAPE
  styleHeaderButton(newBtn);
#else
  LV_UNUSED(newBtn);
#endif
}

std::string ModelLabelsWindow::getFilterText()
{
  auto labels = getLabels();
  auto filter = modelslabels.filteredLabels();
  std::string text;
  int more = 0;
  for (auto sel : filter) {
    if (sel >= labels.size()) continue;
    if (text.empty())
      text = labels[sel];
    else
      more += 1;
  }
  if (text.empty()) return STR_LABELS;
  if (more) text += " +" + std::to_string(more);
  return text;
}

void ModelLabelsWindow::openLabelPanel()
{
  if (labelPanel) return;

  labelPanel = new LabelPanel(this);

  // As many rows as fit, up to 6. Short screens have no room for a title above
  // the sort order.
  constexpr bool sortTitle = LCD_H >= 400;
  constexpr coord_t sortH = EdgeTxStyles::UI_ELEMENT_HEIGHT + (sortTitle ? EdgeTxStyles::STD_FONT_HEIGHT + PAD_TINY : 0);
  constexpr coord_t lineH = ListBox::MENUS_LINE_HEIGHT;
  constexpr coord_t otherH = sortH + PAD_LARGE * 3 + PAD_BORDER * 2;
  constexpr coord_t spaceH = LCD_H - EdgeTxStyles::MENU_HEADER_HEIGHT - PAD_TINY * 2 - (PORTRAIT ? FOOTER_H : 0);
  constexpr coord_t rows = (spaceH - otherH) / lineH < 6 ? (spaceH - otherH) / lineH : 6;
  constexpr coord_t listH = lineH * rows;
  constexpr coord_t h = listH + otherH;

#if LANDSCAPE
  constexpr coord_t panelX = FILTER_BTN_X + FILTER_BTN_W - PANEL_W;
  constexpr coord_t panelY = EdgeTxStyles::MENU_HEADER_HEIGHT + PAD_TINY;
#else
  constexpr coord_t panelX = FILTER_BTN_X;
  constexpr coord_t panelY = LCD_H - FOOTER_H - h;
#endif

  auto card = new Window(labelPanel, {panelX, panelY, PANEL_W, h});
  card->setWindowFlag(OPAQUE);
  card->padAll(PAD_ZERO);
  etx_solid_bg(card->getLvObj(), COLOR_THEME_PRIMARY2_INDEX);
  etx_obj_add_style(card->getLvObj(), styles->rounded, LV_PART_MAIN);
  etx_obj_add_style(card->getLvObj(), styles->border, LV_PART_MAIN);
  etx_obj_add_style(card->getLvObj(), styles->border_color[COLOR_THEME_SECONDARY2_INDEX], LV_PART_MAIN);

  constexpr coord_t inner = PANEL_W - PAD_BORDER * 2 - PAD_LARGE * 2;
  buildLabels(card, {PAD_LARGE, PAD_LARGE, inner, listH});

  coord_t y = listH + PAD_LARGE * 2;
  if (sortTitle) {
    new StaticText(card, {PAD_LARGE, y, inner, EdgeTxStyles::STD_FONT_HEIGHT}, STR_SORT_MODELS_BY);
    y += EdgeTxStyles::STD_FONT_HEIGHT + PAD_TINY;
  }
  new Choice(
      card, {PAD_LARGE, y, inner, 0}, STR_SORT_ORDERS, NAME_ASC, DATE_DES,
      [=]() { return mdlselector->getSortOrder(); },
      [=](int newValue) { modelslabels.setSortOrder((ModelsSortBy)newValue); },
      STR_SORT_MODELS_BY);

  // The tiles are updated when the panel closes. Doing it earlier would add
  // them to the panel's focus group.
  labelPanel->setCloseHandler([=]() {
    labelPanel = nullptr;
    lblselector = nullptr;
    updateFilteredLabels(modelslabels.filteredLabels(), false);
  });
}

void ModelLabelsWindow::buildBody(Window *window)
{
  // Models List
  mdlselector = new ModelsPageBody(window, {MDLS_X, MDLS_Y, MDLS_W, MDLS_H});
  mdlselector->setLblRefreshFunc([=]() { labelRefreshRequest(); });
  auto mdl_obj = mdlselector->getLvObj();
  lv_obj_set_style_max_width(mdl_obj, MDLS_W, LV_PART_MAIN);
  lv_obj_set_style_max_height(mdl_obj, MDLS_H, LV_PART_MAIN);
  etx_scrollbar(mdl_obj);

  if (mdlselector->getSortOrder() == NO_SORT)
    mdlselector->setSortOrder(NAME_ASC);

  #if LANDSCAPE
  constexpr coord_t arrowX = (LCD_W - ARROW_W) / 2;
  new DrawerArrow(window, {arrowX, 0, ARROW_W, MDLS_Y}, mdlselector, true);
  new DrawerArrow(window, {arrowX, MDLS_Y + MDLS_H, ARROW_W, FOOTER_H}, mdlselector, false);
#else
  constexpr coord_t arrowX = FILTER_BTN_X + FILTER_BTN_W;
  constexpr coord_t arrowW = (LAYOUT_BTN_X - arrowX) / 2;
  new DrawerArrow(window, {arrowX, MDLS_Y + MDLS_H, arrowW, FOOTER_H}, mdlselector, true);
  new DrawerArrow(window, {arrowX + arrowW, MDLS_Y + MDLS_H, arrowW, FOOTER_H}, mdlselector, false);
#endif
  updateFilteredLabels(modelslabels.filteredLabels(), false);
}

void ModelLabelsWindow::buildLabels(Window *window, const rect_t& rect)
{
  lblselector =
      new ListBox(window, rect, getLabels());
  auto lbl_obj = lblselector->getLvObj();
  etx_scrollbar(lbl_obj);

  lblselector->setColumnWidth(0, rect.w);

  std::set<uint32_t> filteredLabels = modelslabels.filteredLabels();

  if (g_eeGeneral.labelSingleSelect == 0) {
    lblselector->setMultiSelect(true);
    lblselector->setSelected(filteredLabels);
    lblselector->setMultiSelectHandler([=](std::set<uint32_t> selected,
                                           std::set<uint32_t> oldselection) {
      if (modelslabels.getUnlabeledModels().size() != 0) {
        // Special case for mutually exclusive Unsorted
        bool unsrt_is_selected =
            selected.find(lblselector->getRowCount() - 1) != selected.end();
        bool unsrt_was_selected = oldselection.find(lblselector->getRowCount() -
                                                    1) != oldselection.end();

        // Unsorted was just picked
        if (unsrt_is_selected && !unsrt_was_selected) {
          selected.clear();
          selected.insert(lblselector->getRowCount() - 1);
        } else if (unsrt_is_selected && unsrt_was_selected) {
          selected.erase(selected.find(lblselector->getRowCount() - 1));
        }
      }

      lblselector->setSelected(selected);
      updateFilteredLabels(selected);
    });
  } else {
    if (filteredLabels.size() > 0)
      lblselector->setActiveItem(*filteredLabels.begin());
    lblselector->setPressHandler([=]() {
      int item = lblselector->getActiveItem();
      int selected = lblselector->getSelected();
      std::set<uint32_t> newset;
      // Clicking active label unselects it and selects all models
      if (selected == item) {
        lblselector->setActiveItem(-1);
      } else {
        lblselector->setActiveItem(selected);
        newset.insert(selected);
      }
      updateFilteredLabels(newset);
    });
  }

  updateFilteredLabels(filteredLabels, false);

  lblselector->setGetSelectedSymbol([=](uint16_t row) {
    if (g_eeGeneral.labelSingleSelect)
      return LV_SYMBOL_OK;
    if (lblselector->getSelection().size() == 1)
      return LV_SYMBOL_OK;
    bool hasMoreSelections = false;
    for (uint16_t i = row + 1; i < lblselector->getRowCount(); i += 1)
      if (lblselector->isRowSelected(i)) {
        hasMoreSelections = true;
        break;
      }
    if (!hasMoreSelections)
      return LV_SYMBOL_OK;
    if (row == 0 && (g_eeGeneral.labelMultiMode == 0 || g_eeGeneral.favMultiMode == 0))
      return STR_VCSWFUNC[7]; // AND
    if (g_eeGeneral.labelMultiMode == 0)
      return STR_VCSWFUNC[7]; // AND
    return STR_VCSWFUNC[8]; // OR
  });

  lblselector->setLongPressHandler([=]() {
    int selected = lblselector->getSelected();
    auto labels = getLabels();

    if (selected < (int)labels.size()) {
      std::string selectedLabel = labels.at(selected);

      if (selectedLabel != STR_UNLABELEDMODEL) {
        Menu *menu = new Menu();
        menu->setTitle(selectedLabel);
        menu->addLine(STR_RENAME_LABEL, [=]() {
          auto oldLabel = labels[selected];
          strncpy(tmpLabel, oldLabel.c_str(), LABEL_LENGTH);
          tmpLabel[LABEL_LENGTH] = '\0';
          new LabelDialog(tmpLabel, LABEL_LENGTH, STR_ENTER_LABEL, [=](std::string newLabel) {
            if (newLabel.size() > 0) {
              auto rndialog =
                  new ProgressDialog(STR_RENAME_LABEL, [=]() {});
              modelslabels.renameLabel(
                  oldLabel, newLabel, [=](const char *name, int percentage) {
                    rndialog->setTitle(std::string(STR_RENAME_LABEL) + " " +
                                       name);
                    rndialog->updateProgress(percentage);
                    if (percentage >= 100) rndialog->closeDialog();
                  });
              auto labels = getLabels();
              lblselector->setNames(labels);
              mdlselector->clearButtons();
              updateFilteredLabels(modelslabels.filteredLabels(), false);
            }
          });
          return 0;
        });
        menu->addLine(STR_DELETE_LABEL, [=]() {
          auto labelToDelete = labels[selected];
          new ConfirmDialog(
              STR_DELETE_LABEL, labelToDelete.c_str(), [=]() {
                auto deldialog =
                    new ProgressDialog(STR_DELETE_LABEL, [=]() {});
                modelslabels.removeLabel(
                    labelToDelete, [=](const char *name, int percentage) {
                      deldialog->setTitle(std::string(STR_DELETE_LABEL) + " " +
                                          name);
                      deldialog->updateProgress(percentage);
                      if (percentage >= 100) deldialog->closeDialog();
                    });
                auto labels = getLabels();
                std::set<uint32_t> newset;
                lblselector->setNames(labels);
                lblselector->setSelected(newset);
                if (g_eeGeneral.labelSingleSelect) {
                  if (selected == lblselector->getActiveItem())
                    lblselector->setActiveItem(-1);
                  else
                    newset.insert(lblselector->getActiveItem());
                }
                mdlselector->clearButtons();
                updateFilteredLabels(newset);
              });
          return 0;
        });
        if (modelslabels.getLabels().size() > 1) {
          if (selected != 0) {
            menu->addLine(STR_MOVE_UP, [=]() {
              moveLabel(selected, -1);
              return 0;
            });
          }
          if (selected != (int)modelslabels.getLabels().size() - 1) {
            menu->addLine(STR_MOVE_DOWN, [=]() {
              moveLabel(selected, 1);
              return 0;
            });
          }
        }
      }
    }
  });
}

void ModelLabelsWindow::moveLabel(int selected, int direction)
{
  int swapSelected = selected + direction;

  modelslabels.moveLabelTo(selected, swapSelected);

  std::set<uint32_t> newset = lblselector->getSelection();
  bool isSelected = newset.find(selected) != newset.end();
  bool isSwapSelected = newset.find(swapSelected) != newset.end();
  if (isSelected && !isSwapSelected) {
    newset.erase(newset.find(selected));
    newset.insert(swapSelected);
  } else if (isSwapSelected && !isSelected) {
    newset.erase(newset.find(swapSelected));
    newset.insert(selected);
  }

  lblselector->setNames(getLabels());

  if (g_eeGeneral.labelSingleSelect) {
    int active = lblselector->getActiveItem();
    if (active == selected) {
      lblselector->setActiveItem(swapSelected);
      newset.insert(swapSelected);
    } else if (active == swapSelected) {
      lblselector->setActiveItem(selected);
      newset.insert(selected);
    } else if (active >= 0) {
      newset.insert(active);
    }
  }

  lblselector->setSelected(newset);
  updateFilteredLabels(newset);
}

void ModelLabelsWindow::updateFilteredLabels(std::set<uint32_t> selected,
                                             bool setdirty)
{
  LabelsVector sellabels;
  LabelsVector labels = getLabels();
  for (auto sel : selected) {
    if (sel < labels.size()) sellabels.push_back(labels[sel]);
  }
  if (setdirty) {  // Save to file?
    modelslabels.setFilteredLabels(selected);
    modelslabels.setDirty();
  }
  filterButton->update(getFilterText());
  if (labelPanel) return;  // updated when the panel closes
  mdlselector->setLabels(sellabels);  // Update the list
}

void ModelLabelsWindow::labelRefreshRequest()
{
  if (lblselector) lblselector->setNames(getLabels());
  filterButton->update(getFilterText());
}

void ModelLabelsWindow::setTitle()
{
  auto curModel = modelslist.getCurrentModel();
  auto modelName = curModel != nullptr ? curModel->modelName : STR_NONE;

  std::string title2 = STR_ACTIVE;
  title2 += ": ";
  title2 += modelName;

  header->setTitle(STR_MANAGE_MODELS);
  header->setTitle2(title2);
}
