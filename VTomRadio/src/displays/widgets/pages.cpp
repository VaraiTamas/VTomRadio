
#include "../../core/options.h"
#if DSP_MODEL!=DSP_DUMMY
#include "../display_select.h"
#include "pages.h"
#include "widgets.h"

void Pager::begin(){

}

void Pager::loop(){
  for(const auto& p: _pages)
    if(p->isActive()) p->loop();
}

Page& Pager::addPage(Page* page, bool setNow){
  _pages.push_back(page);
  if(setNow) setPage(page);
  return *page;
}

bool Pager::removePage(Page* page){
  page->setActive(false);
  dsp.clearDsp();
 // dsp.fillScreen(config.theme.background);  // vagy TFT_BLACK
  auto i = std::find_if(_pages.begin(), _pages.end(), [&page](const Page* pn){ return page == pn; });
  if (i != _pages.end()){
    delete (*i);
    (*i) = nullptr;
    _pages.erase(i);
    return true;
  }
  return false;
}

void Pager::setPage(Page* page, bool black, bool clear){
  for(const auto& p: _pages) p->setActive(false);
  if(clear) dsp.clearDsp(black);
  page->setActive(true);
  VuWidget::setLabelsDrawn(false); // A következő megjelenésnél újrarajzolja az L R feliratot.
}

// Repaints the currently visible pages from scratch (used to fill the screen capture buffer).
void Pager::redraw(){
  std::list<Page*> visible;
  for(const auto& p: _pages) if(p->isActive()) visible.push_back(p);
  if(visible.empty()) return;
  for(const auto& p: _pages) p->setActive(false);
  dsp.clearDsp(false);
  for(const auto& p: visible) p->setActive(true);
  VuWidget::setLabelsDrawn(false);
}



/*******************************************************/
Page::~Page() {
  for (const auto& w : _widgets) removeWidget(w);
  // what about deleting _pages ???
}

void Page::loop() {
  if(!_active) return;
  // Light widgets (e.g. the VU meter) run on every pass. A full-width scroller needs ~10 ms of SPI time,
  // so only one of them may draw per pass; the starting widget rotates so none of them starves.
  static uint8_t turn = 0;
  Widget* heavy[8];
  size_t  count = 0;
  for (const auto& w : _widgets) {
    if (w->isHeavy() && count < 8) heavy[count++] = w;
    else w->loop();
  }
  for (size_t i = 0; i < count; i++) {
    size_t index = (turn + i) % count;
    if (heavy[index]->step()) {
      turn = index + 1;
      break;
    }
  }
}

Widget& Page::addWidget(Widget* widget) {
  _widgets.push_back(widget);
  widget->setActive(_active, _active);
  return *widget;
}

bool Page::removeWidget(Widget* widget){
  widget->setActive(false, _active);
  auto i = std::find_if(_widgets.begin(), _widgets.end(), [&widget](const Widget* wn){ return widget == wn; });
  if (i != _widgets.end()){
    delete (*i);
    (*i) = nullptr;
    _widgets.erase(i);
    return true;
  }
  return false;

  //return _widgets.remove(widget);
}

Page& Page::addPage(Page* page){
  _pages.push_back(page);
  return *page;
}

bool Page::removePage(Page* page){
  auto i = std::find_if(_pages.begin(), _pages.end(), [&page](const Page* pn){ return page == pn; });
  if (i != _pages.end()){
    delete (*i);
    (*i) = nullptr;
    _pages.erase(i);
    return true;
  }
  return false;
//  return _pages.remove(page);
}

void Page::setActive(bool act) {
  for(const auto& w: _widgets) w->setActive(act);
  for(const auto& p: _pages) p->setActive(act);
  _active = act;
}

bool Page::isActive() {
  return _active;
}

#endif // #if DSP_MODEL!=DSP_DUMMY