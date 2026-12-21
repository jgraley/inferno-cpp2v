#include "depth_agent.hpp"
#include "../search_replace.hpp" 
#include "../scr_engine.hpp" 
#include "../conjecture.hpp" 
#include "link.hpp"
#include "db/x_tree_database.hpp"
#include "sym/boolean_operators.hpp"
#include "sym/predicate_operators.hpp"
#include "sym/symbol_operators.hpp"
#include "sym/lazy_eval.hpp"
#include "lang/render.hpp"

using namespace VN;
using namespace SYM;

//---------------------------------- DepthAgent ------------------------------------    

shared_ptr<PatternQuery> DepthAgent::GetPatternQuery() const
{
	ASSERT( terminus )("Terminus has not been specified for ")(*this);
    auto pq = make_shared<PatternQuery>();
    
    pq->RegisterDecision( false ); // Exclusive, please.
    pq->RegisterNormalLink( PatternLink(&terminus) );
    
    // Allow subclasses to further restrict
    PatternQueryRestrictions( pq );
    
    return pq;
}


Agent::ReplacePatchPtr DepthAgent::GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                                         PatternLink me_plink, 
                                                         XLink key_xlink,
                                                         const SCREngine *acting_engine ) 
{
    INDENT("#");
	(void)me_plink;
    
    // Recurse at the terminus
    PatternLink terminus_plink(&terminus);
    list<Agent::ReplacePatchPtr> child_commands;
    child_commands.push_back( terminus_plink.GetChildAgent()->GenReplaceLayout(kit, terminus_plink, acting_engine) );

    // Make a tree zone for the nodes we covered
    XLink terminus_key_xlink = acting_engine->GetKey( terminus_plink ); //TODO just use key_xlink?
    ASSERT(terminus_key_xlink);// this could mean replace is being attempted on a DepthAgent in an abnormal context
    auto new_zone = TreeZone( key_xlink, vector<XLink>{terminus_key_xlink} );   

    return make_shared<TreePatch>( new_zone, move(child_commands) );
}


Graphable::NodeBlock DepthAgent::GetGraphBlockInfo() const
{
    NodeBlock block;
    block.bold = true;
    block.shape = "square";
    block.block_type = Graphable::NODE_SHAPED;
    block.node = GetPatternPtr();
    auto link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(GetTerminus()->get()), 
              list<string>{},
              list<string>{},
              phase,
              GetTerminus() );
    block.item_blocks = { { "terminus", 
                           "", 
                           true,
                           { link } } };
    return block;
}


bool DepthAgent::IsStatemental() const
{
	return false; // Stuff etc are expressional by rule #964
}


Syntax::Validity DepthAgent::GetValidityWhenPointerIs( TreePtr<Node> ) const
{
	return Validity::uncertain; // this node can go anywhere
}

//---------------------------------- ChildAgent ------------------------------------    

SYM::Lazy<SYM::BooleanExpression> ChildAgent::SymbolicNormalLinkedQueryPRed(PatternLink keyer_plink) const
{
    PatternLink terminus_plink(&terminus);
    return MakeLazy<ParentOperator>( MakeLazy<SymbolVariable>(terminus_plink) ) ==
           MakeLazy<SymbolVariable>(keyer_plink);
}


Syntax::Production ChildAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::PREFIX;
}


string ChildAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	(void)surround_prod;
	string s = "⧥=1⩨";
	return s + renderer->DoRender( &terminus, Syntax::Production::PREFIX, policy ); 
}    
    
    
Graphable::NodeBlock ChildAgent::GetGraphBlockInfo() const
{
    // The Child node appears as a small circle with the text #==1 in it. The terminus block emerges from the
    // right of the circle. 1 implies the tendancy to match exactly one level. See #256.
    NodeBlock block = DepthAgent::GetGraphBlockInfo();
    block.title = "Child";
    block.symbol = "⧥=1⩨"; // TODO this can be generated when Stuff nodes are generalised, see #256
    return block;
}

//---------------------------------- StuffAgent ------------------------------------    

void StuffAgent::PatternQueryRestrictions( shared_ptr<PatternQuery> pq ) const
{
    if( recurse_restriction )
        pq->RegisterMultiplicityLink( PatternLink(&recurse_restriction) );
}                                                      


SYM::Lazy<SYM::BooleanExpression> StuffAgent::SymbolicNormalLinkedQueryPRed(PatternLink keyer_plink) const
{
    PatternLink terminus_plink(&terminus);
    auto expr = MakeLazy<BooleanConstant>(true);
    
    expr &= MakeLazy<SymbolVariable>(terminus_plink) >= 
            MakeLazy<SymbolVariable>(keyer_plink);
            
    expr &= MakeLazy<SymbolVariable>(terminus_plink) <= 
            MakeLazy<LastDescendantOperator>( MakeLazy<SymbolVariable>(keyer_plink) );
    
    return expr;
}


void StuffAgent::RunRegenerationQueryImpl( DecidedQueryAgentInterface &query,
                                           const SolutionMap *hypothesis_links,
                                           PatternLink keyer_plink,
                                           const XTreeDatabase *x_tree_db ) const
{
    INDENT("#");
    ASSERTTHIS();
    ASSERT( terminus )("Stuff node without terminus, seems pointless, if there's a reason for it remove this assert");

    if( !recurse_restriction )
        return;

    XLink keyer_xlink = hypothesis_links->at(keyer_plink);
    TRACE("SearchContainer agent ")(*this)(" terminus pattern is ")(*(terminus))(" at ")(keyer_xlink)("\n");
    
    PatternLink terminus_plink(&terminus);
    XLink req_terminus_xlink = hypothesis_links->at(terminus_plink); 
    
    XLink xlink = req_terminus_xlink;
    auto xpr_ss = MakeTreeNode<SubSequence>();
    while(xlink != keyer_xlink)
    {       
        xlink = x_tree_db->TryGetParentXLink(xlink);
        
        // Putting this here excludes the terminus, as required
        TRACEC("Move to parent ")(xlink)("\n");
        xpr_ss->elts.push_front( xlink );      
    }
    
    query.RegisterMultiplicityNode( PatternLink(&recurse_restriction), xpr_ss ); // Links into X    
}
    
    
Syntax::Production StuffAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::PREFIX; 
}


string StuffAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	(void)surround_prod;
	
	// Refuse to treat restriction or terminus as being in a record, even if the Stuff node is	
	policy.context = make_shared<any>(); // No access specs here

	string s;
	if( recurse_restriction )
		s += "⧥" + renderer->DoRender( &recurse_restriction, Syntax::Production::BOOT, policy) + "⩨";
	else
		s += "⩩";
	s += renderer->DoRender( &terminus, Syntax::Production::PREFIX, policy ); 
	
	if( policy.pointer_archetype && policy.pointer_archetype->IsType() )	// TODO what about ChildAgent	 
		s = "⍑" + s;	// Typaliser only operates on primary expressions, see parser
	return s;
}    
    
    
Graphable::NodeBlock StuffAgent::GetGraphBlockInfo() const
{
    // The Stuff node appears as a small square with a # character inside it. The terminus block emerges from the
    // right of the circle. # is chosen (as is the name Stuff) for its resemblence to * because
    // the nodes are both able to wildcard multiple nodes in the input tree.
    NodeBlock block = DepthAgent::GetGraphBlockInfo();
    block.title = "Stuff"; 
    block.symbol = "⩩"; 
    if( recurse_restriction )
    {
		block.symbol = "⧥"; 
        auto link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(recurse_restriction.get()), 
                  list<string>{},
                  list<string>{},
                  phase,
                  &recurse_restriction );
        block.item_blocks.push_back( { "recurse_restriction", 
                                      "", 
                                      false,
                                      { link } } );
    }
    return block;
}
