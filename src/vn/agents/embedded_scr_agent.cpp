#include "embedded_scr_agent.hpp"
#include "../search_replace.hpp" 
#include "../scr_engine.hpp"
#include "../db/duplicate.hpp"
#include "link.hpp"
#include "lang/render.hpp"

using namespace VN;

EmbeddedSCRAgent::EmbeddedSCRAgent() :
    is_search( false )
{
}


EmbeddedSCRAgent::EmbeddedSCRAgent( TreePtr<Node> sp, TreePtr<Node> rp, bool is_search_ ) :
    search_pattern( sp ),
    replace_pattern( rp ),
    is_search( is_search_ )
{
}


shared_ptr<PatternQuery> EmbeddedSCRAgent::GetPatternQuery() const
{
    auto pq = make_shared<PatternQuery>();
    pq->RegisterNormalLink( PatternLink(GetThrough()) );
    return pq;
}


void EmbeddedSCRAgent::MaybeChildrenPlanOverlay( SCREngine *acting_engine,
												 PatternLink me_plink, 
                                                 PatternLink bottom_layer_plink )
{    
	(void)me_plink;
    // Make embedded engines "invisible" to Delta key propagation (i.e. Autolocated see #342)
    PatternLink through_plink(GetThrough());
    through_plink.GetChildAgent()->PlanOverlay(acting_engine, through_plink, bottom_layer_plink);   
}                                      


list<PatternLink> EmbeddedSCRAgent::GetVisibleChildren( Path v ) const
{
	(void)v;
    // it's an embedded engines, so set up a container containing only "through", not "compare" or "replace"
    list<PatternLink> plinks;
    plinks.push_back( PatternLink(GetThrough()) );
    return plinks;
}


bool EmbeddedSCRAgent::IsSearch() const
{ 
    return is_search; 
}


TreePtr<Node> EmbeddedSCRAgent::GetEmbeddedSearchPattern() const 
{ 
    return search_pattern; 
}


TreePtr<Node> EmbeddedSCRAgent::GetEmbeddedReplacePattern() const 
{ 
    return replace_pattern; 
}


TreePtr<Node> EmbeddedSCRAgent::EvolveIntoEmbeddedCompareReplace()
{
	auto agent_node = MakeTreeNode<EmbeddedSCRAgent>(search_pattern, replace_pattern, false);
	agent_node->through = through;
	agent_node->pre_restriction_archetype_node = pre_restriction_archetype_node;
	agent_node->pre_restriction_archetype_ptr = pre_restriction_archetype_ptr;	
	return agent_node;
}


Syntax::Production EmbeddedSCRAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::VN_COMMAND;
}


string EmbeddedSCRAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	(void)surround_prod;
	if( search_pattern!=replace_pattern || is_search )	
		return "😦"; // Should have done pattern transformations to get rid of this

	Syntax::Production elt_prod = (IsStatemental() || Syntax::IsRequireSemicolon(surround_prod)) ? 
	                              Syntax::Production::VN_COMMAND_SEMICOLON : 
	                              Syntax::Production::VN_COMMAND;
	                              
    bool need_embed = true;
//    if( auto through_agent = TryAsAgentConst(through) )
//		if( dynamic_cast<const EmbeddedSCRAgent *>(through_agent) )
//			need_embed = false;

	// We must render the through pattern, but it isn't part of the embedded C&R operation,
	// so we want it to look like it isn't part of this node. So, we add a separator and 
	// render the ꩜ as if a prefix operator. When parsing, the ꩜ needs to have PREFIX
	// precedence and we'll have to recognise the pattern of the two productions.
	// All of this is contrived st when multiple ꩜ are chained via through pattern, 
	// we get eg x⨟꩜y3⨟꩜y2⨟꩜y1 which avoids implying nesting. TODO make sure we 
	// run them in the correct order, innermost first as implied by tree structure
	// i.e. doing it on the unwind.
	// Functional nesting i.e. chaining via stem should look like x⨟꩜(y⨟꩜z) which will 
	// indent as required. If the ꩜<pattern> are a production it would be at 
	// Boost(VN_COMMAND) to get left-association.
	return renderer->DoRenderPreserve( (TreePtr<Node>)(*GetThrough()), elt_prod, policy ) + 
		   (need_embed ? "⇒" : "") +
		   "꩜" + 
		   renderer->DoRenderPreserve( search_pattern, elt_prod, policy ); // Left-associative 
}    
       

Graphable::NodeBlock EmbeddedSCRAgent::GetGraphBlockInfo() const
{
    list<ItemBlock> item_blocks;
    // Actually much simpler in graph trace mode - just show the base node and plink
    auto compare_link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(search_pattern.get()),
                                                      list<string>{},
                                                      list<string>{""},
                                                      IN_COMPARE_AND_REPLACE,
                                                      &search_pattern );                                  
    item_blocks.push_back( { "search/compare", 
                            "",
                            true,
                            { compare_link } } );

    if( replace_pattern && replace_pattern != search_pattern )
    {
        auto replace_link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(replace_pattern.get()),
                                                     list<string>{},
                                                     list<string>{""},
                                                     IN_REPLACE_ONLY,
                                                     &replace_pattern );                                  
    
        item_blocks.push_back( { "replace",
                                "",
                                true,
                                { replace_link } } );
    }
   
    auto link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(GetThrough()->get()), 
              list<string>{},
              list<string>{},
              phase,
              GetThrough() );
    item_blocks.push_front( { "through", 
                             "",
                             true,
                             { link } } );
    NodeBlock block = { false, GetName(), "", "", CONTROL, GetPatternPtr(), item_blocks };
    return block;
}

