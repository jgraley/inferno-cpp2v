#include "autolocating_agent.hpp"
#include "conjecture.hpp"
#include "link.hpp"
#include "sym/boolean_operators.hpp"
#include "sym/predicate_operators.hpp"
#include "sym/symbol_operators.hpp"
#include "up/patches.hpp"

using namespace VN;
using namespace SYM;

//---------------------------------- AutolocatingAgent ------------------------------------    

list<PatternLink> AutolocatingAgent::GetAutolocatedChildren() const
{
	return GetChildren();
}


bool AutolocatingAgent::IsStatemental() const
{
	list<PatternLink> plinks = GetAutolocatedChildren();
	list<bool> sml;
	for( PatternLink plink : plinks )
		sml.push_back( plink.GetChildAgent()->IsStatemental() );	
	bool statemental = false;
	for( bool sm : sml )
		statemental = statemental || sm;
	return statemental;
}


Syntax::Validity AutolocatingAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	list<PatternLink> plinks = GetAutolocatedChildren();
	list<Validity> vl;
	FTRACE("AL\n");
	for( PatternLink plink : plinks )
	{
		Validity v = plink.GetPatternTreePtr()->GetValidityWhenPointerIs( archetype );	
		// Allow agent to modify validity results from children
		v = CustomiseValidity( v, plink );
		vl.push_back(v);
	}
	
	// Start uncertain for the case of no children. Then: yes beats uncertain, no beats both yes and uncertain.
	// Enums are ordered st we can do a min() for this.
	Validity valid = Validity::uncertain;
	for( Validity v : vl )
		valid = (Validity)std::min((unsigned)valid, (unsigned)v);
	return valid;
}


Syntax::Validity AutolocatingAgent::CustomiseValidity( Validity initial_validity, PatternLink ) const
{
	return initial_validity; // default is no change
}


Lazy<BooleanExpression> AutolocatingAgent::SymbolicNormalLinkedQuery(PatternLink keyer_plink) const
{
    Lazy<BooleanExpression> my_expr = SYM::MakeLazy<SYM::BooleanConstant>(true);
	shared_ptr<PatternQuery> pq = GetPatternQuery();

    for( PatternLink plink : pq->GetNormalLinks() )
        my_expr &= MakeLazy<SymbolVariable>(keyer_plink) == MakeLazy<SymbolVariable>(plink);
    
    my_expr &= SymbolicAutolocatingQuery(keyer_plink);
    my_expr &= SymbolicPreRestriction(keyer_plink) |
                 (MakeLazy<SymbolVariable>(keyer_plink) == MakeLazy<SymbolConstant>(XLink::MMAX));

    return my_expr;
}


void AutolocatingAgent::RunAutolocatingQuery( XLink common_xlink ) const
{
	(void)common_xlink;
    // No restriction by default
}


SYM::Lazy<SYM::BooleanExpression> AutolocatingAgent::SymbolicAutolocatingQuery(PatternLink keyer_plink) const
{
	(void)keyer_plink;
    return SYM::MakeLazy<SYM::BooleanConstant>(true); // TODO don't like this, belongs in ConjuctionAgent
}


Agent::ReplacePatchPtr AutolocatingAgent::GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                                                PatternLink me_plink, 
                                                                XLink key_xlink,
                                                                const SCREngine *acting_engine )
{
	shared_ptr<PatternQuery> pq = GetPatternQuery();
    auto plinks = pq->GetNormalLinks();
    if( plinks.size() == 1 )
    {
        // Unambiguous path through replace pattern so we can continue to overlay
        PatternLink replace_plink = SoloElementOf(plinks);
        ASSERT( replace_plink );          
        return replace_plink.GetChildAgent()->GenReplaceLayout(kit, replace_plink, acting_engine);    
    }
    else
    {
        return AgentCommon::GenReplaceLayoutImpl(kit, me_plink, key_xlink, acting_engine);
    }
}                                         


bool AutolocatingAgent::IsNonTrivialPreRestriction(const TreePtrInterface *tpi) const
{
    if( !AgentCommon::IsNonTrivialPreRestriction(tpi) )
    {
		//FTRACE("AC says no ")(GetArchetypeNode())("\n");
		return false;
	}
				
	// This is autolocating agents, so normal children are autolocating which means
	// they must match the same XLink. If one of them restricts this XLink then we don't have
	// to due to global and-rule.
	//FTRACE(GetPatternQuery()->GetNormalLinks())("\n")
	//      (AreChildrenRestricting())("\n")
	//      (!AnyOf( AreChildrenRestricting() ))("\n");
	return !AnyOf( AreChildrenRestricting() );
} 


bool AutolocatingAgent::IsSelfOrChildrenFixedType() const 
{
	return AnyOf( AreChildrenFixedType() );
}


vector<bool> AutolocatingAgent::AreChildrenRestricting() const
{
	vector<bool> vb;
	shared_ptr<PatternQuery> pq = GetPatternQuery();   
    for( PatternLink child_link : pq->GetNormalLinks() )
    {
		Agent *child_agent = child_link.GetChildAgent();
		vb.push_back(
		    child_agent->IsSelfOrChildrenFixedType() ||
		    child_agent->IsNonTrivialPreRestriction(child_link.GetPatternTreePtrInterface()) );
	}
	return vb;
}


vector<bool> AutolocatingAgent::AreChildrenFixedType() const
{
	vector<bool> vb;
	shared_ptr<PatternQuery> pq = GetPatternQuery();   
    for( PatternLink child_link : pq->GetNormalLinks() )
    {
		TreePtr<Node> child_node = child_link.GetPatternTreePtr();
		ASSERT( child_node );
		Agent *child_agent = Agent::TryAsAgent(child_node);
		ASSERT( child_agent )
		      (child_node)(" should be an agent\n")
		      ("Note: all nodes in a pattern must be agents (use StandardAgent for X tree nodes)" );
		vb.push_back( child_agent->IsSelfOrChildrenFixedType() );
	}
	return vb;
}


