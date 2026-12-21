#pragma once
#include "system_state_forward.hpp"

namespace economy {
struct mine_order {
	float size;
	float demand;
	float spent;
};

float mine_development_limit(sys::state const& state, dcon::nation_id owner, dcon::province_id p, dcon::commodity_id c);
mine_order plan_mine_expansion(float size, float limit, float budget, float wage, float availability);
void update_production_investement_consumption(sys::state& state);
}
