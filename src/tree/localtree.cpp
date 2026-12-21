#include "localtree.hpp"
#include "node/specialise_oostd.hpp"
#include "node/node.hpp"
#include "tree/type_data.hpp"
#include "tree/cpptree.hpp"
#include "tree/sctree.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.location.hpp"

using namespace LocalTree;

//////////////////////////// GlobalsModule ///////////////////////////////

string GlobalsModule::GetKeyword( Policy ) const
{
	return "globals_module";
}


list<string> TempReturnAddress::RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy) const
{
	if( policy.hide_local_dominants )
		return {};
	else
		return { renderer->DoRenderSignifier(this, policy) };
}
