// the five copies of the card factory (card_factory.h), one in each object that uses it.
#include "card_factory.h"

#include "state_customization.h"
#include "state_inventory.h"
#include "state_summary_event.h"
#include "state_workshop.h"
#include "zf_eventmanager.h"

template class CardFactory<CustomizationState>;
template class CardFactory<InventoryState>;
template class CardFactory<SummaryStateEvent>;
template class CardFactory<WorkshopState>;
template class CardFactory<ZFEventManager>;
