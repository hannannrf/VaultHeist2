#pragma once
#include "Screen.h"
#include "Ui.h"

// Campaign map: the detective's pin board. Ten case files (two per act) joined by red
// string, each showing LOCKED / OPEN / CLEARED and its best stars. Click an open file.
class CampaignMap : public Screen {
public:
    CampaignMap(Game& owner);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

private:
    Button back;
    int hover;
    float age;

    sf::FloatRect cardBox(int level) const;
};
