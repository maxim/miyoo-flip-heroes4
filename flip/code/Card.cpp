// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Card.h"
#include "Panel.h"

namespace flip::Panels {
using namespace Paint;
using enum Button;

// The game pads some texts with empty lines, to scroll them into view.
static std::string WithoutPadding(const std::string& text) {
  constexpr const char* blank = " \t\r\n";
  auto first = text.find_first_not_of(blank);
  return first == std::string::npos ? "" : text.substr(first,text.find_last_not_of(blank)-first+1);
}

// A short message gets a short card, so there's less to look over.
class Reader final : public Panel {
 public:
  Reader(Card content, std::function<void(int)> callback, std::function<bool()> finished)
      : card(std::move(content)), done(std::move(callback)), over(std::move(finished)) {
    selected = std::clamp(card.focus,0,std::max(0,Count()-1));
    lines = Wrap(Type::Read,WithoutPadding(card.text),card.picture ? 426 : width-2*side);

    int rest = Top()+FactsHeight()+PicturesHeight()+ChoicesHeight()+bottom;
    int least = card.picture ? 136 : 0;
    int wanted = std::max(int(lines.size())*pitch,least);
    height = std::min(rest+wanted,456);
    perPage = std::max((height-rest)/pitch,std::min(1,int(lines.size())));
  }

  bool Over() const override { return over && over(); }

  void Press(Button b) override {
    if (b == X && card.more.action) return card.more.action();
    if (b == A || b == Start || (b == B && CanLeave()) || (b == X && Count() < 2)) {
      int answer = b == B && Count() > 1 ? -1 : selected;
      Close();
      if (done) done(answer);
      return;
    }
    int step = b == L1 ? 1-perPage : b == R1 ? perPage-1 : 0;
    if (IsDirection(b)) {
      int d = b == Up || b == Left ? -1 : 1;
      if (Count() > 1) selected = (selected+Count()+d)%Count();
      else step = d*((b == Up || b == Down) ? 2 : perPage-1);
    }
    if (IsDirection(b) || step) {
      first = std::clamp(first+step,0,std::max(0,int(lines.size())-perPage));
      canvas.Drop();
    }
  }

  Guide Help() const override {
    Guide help{{{A},"",Count() < 2 ? "Continue" : "Choose"}};
    if (CanLeave()) help.push_back({{B},"",Count() < 2 ? "Continue" : "Back"});
    if (Count() > 1) help.push_back({{Left,Right},"","Change choice"});
    if (card.more.action) help.push_back({{X},"",card.more.label});
    if (Long()) help.push_back({{L1,R1},"","Page"});
    return help;
  }

  std::string Inspect() const override { return card.title+"\n"+card.text; }
  void Draw() override {
    DimScreen();
    canvas.Paint({(Display.w-width)/2,(Display.h-height)/2,width,height},[this] { DrawPage(); });
    canvas.Show();
  }

 private:
  static constexpr int width = 608, side = 26, pitch = 26, bottom = 48;
  int Top() const { return card.title.empty() ? 24 : 58; }
  int Count() const { return int(card.choices.size()); }
  bool CanLeave() const { return card.cancel || Count() < 2; }
  bool Long() const { return int(lines.size()) > perPage; }
  // The game's pictures are small. More than twice their size, they blur.
  int PictureSize() const {
    int tallest = 0;
    for (auto& picture : card.pictures) if (picture.icon) tallest = std::max(tallest,picture.icon->h);
    return std::min(2*tallest,92);
  }
  int PicturesHeight() const {
    bool labelled = false;
    for (auto& picture : card.pictures) labelled |= !picture.label.empty();
    return card.pictures.empty() ? 0 : PictureSize()+(labelled ? 38 : 12);
  }
  int FactsHeight() const { return card.facts.empty() ? 0 : (int(card.facts.size())+1)/2*pitch+12; }
  int ChoicesHeight() const { return Count() > 1 ? 58 : 0; }

  void DrawPage() {
    Slab({0,0,width,height});
    if (!card.title.empty()) {
      auto title = Fit(Type::Title,card.title,width-2*side);
      Text(Type::Title,{(width-Width(Type::Title,title))/2,14},title,Colors::Gold);
      Rule({side,46},width-2*side);
    }

    DrawFacts(Top());
    int top = Top()+FactsHeight();
    int left = side;
    if (card.picture) { Picture({side,top,110,126},card.picture); left = 148; }
    // Centred like the game's own messages, unless it's long enough to read as a page.
    bool centred = !card.picture && int(lines.size()) <= 6;
    for (int i = 0; i < perPage && first+i < int(lines.size()); ++i) {
      auto& line = lines[first+i];
      int x = centred ? (width-Width(Type::Read,line))/2 : left;
      Text(Type::Read,{x,top+i*pitch},line);
    }
    Scroll({width-20,top,5,perPage*pitch},first,perPage,int(lines.size()));

    int y = top+perPage*pitch;
    DrawPictures(y);
    if (Count() > 1) DrawChoices(y+PicturesHeight()+4);
    DrawHints();
  }

  // Down the left column first, so related numbers stay together.
  void DrawFacts(int y) {
    constexpr int gutter = 36, column = (width-2*side-gutter)/2;
    int n = int(card.facts.size()), rows = (n+1)/2;
    for (int i = 0; i < n; ++i) {
      auto& [name,value] = card.facts[i];
      int x = side+i/rows*(column+gutter), line = y+i%rows*pitch;
      Text(Type::Read,{x,line},Fit(Type::Read,name,column-Width(Type::Read,value)-8),Colors::Muted);
      Text(Type::Read,{x+column-Width(Type::Read,value),line},value);
    }
  }

  void DrawPictures(int y) {
    int n = int(card.pictures.size());
    if (!n) return;
    int step = std::min((width-2*side)/n,card.matched ? width : 180);
    int x = (width-step*n)/2;
    for (auto& [icon,label] : card.pictures) {
      Picture({x+4,y+8,step-8,PictureSize()},icon);
      auto type = Width(Type::Read,label) <= step-8 ? Type::Read : Type::Label;
      auto s = Fit(type,label,step-8);
      Text(type,{x+(step-Width(type,s))/2,y+PictureSize()+10},s);
      x += step;
    }
  }

  // Equal, unless that would cut off the words on one of them.
  std::vector<int> ButtonWidths(int start, int shown) const {
    constexpr int around = 28;
    int row = width-2*side, needed = 0, widest = 0;
    std::vector<int> widths;
    for (int i = start; i < start+shown; ++i) {
      widths.push_back(Width(Type::Read,card.choices[i])+around);
      needed += widths.back();
      widest = std::max(widest,widths.back());
    }
    bool equal = widest <= row/shown || needed > row || card.matched;
    for (int& w : widths) w = equal ? row/shown : w+(row-needed)/shown;
    return widths;
  }

  void DrawChoices(int y) {
    int n = Count(), shown = std::min(n,3);
    int start = std::clamp(selected-1,0,n-shown);
    auto widths = ButtonWidths(start,shown);
    int x = side;
    for (int i = 0; i < shown; ++i) {
      bool active = i+start == selected;
      Rect r{x+3,y,widths[i]-6,46};
      Plate(r,7,active ? Colors::Gold : Color{66,52,36});
      auto s = Fit(Type::Read,card.choices[i+start],r.w-14);
      Text(Type::Read,{r.Center().x-Width(Type::Read,s)/2,r.y+10},s,active ? Colors::Ink : Colors::Text);
      x += widths[i];
    }
  }

  void DrawHints() {
    HintsList hints;
    if (Count() > 1) hints.emplace_back(A,"Choose");
    else hints.emplace_back(A,Count() ? card.choices[0] : "Close");
    if (Count() > 1 && card.cancel) hints.emplace_back(B,"Back");
    if (card.more.action) hints.emplace_back(X,card.more.label);
    if (Long()) {
      hints.emplace_back(L1,"Previous");
      hints.emplace_back(R1,"Next");
    }
    Hints({side,height-38},hints,width-side);
    if (Count() > 3) {
      auto position = std::to_string(selected+1)+" / "+std::to_string(Count());
      Text(Type::Label,{width-side-Width(Type::Label,position),height-37},position,Colors::Muted);
    }
  }

  Card card;
  std::function<void(int)> done;
  std::function<bool()> over;
  Canvas canvas;
  int first = 0, selected, perPage, height;
  std::vector<std::string> lines;
};

void ShowCard(Card card,std::function<void(int)> chosen,std::function<bool()> over) {
  if (card.choices.empty()) card.choices.emplace_back("OK");
  Show(std::make_unique<Reader>(std::move(card),std::move(chosen),std::move(over)));
}
void TextPage(std::string title,std::string text) {
  Show(std::make_unique<Reader>(Card{std::move(title),std::move(text)},nullptr,nullptr));
}
}
