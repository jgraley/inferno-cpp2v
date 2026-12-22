#include "star_agent.hpp"
#include "../subcontainers.hpp" 
#include "../search_replace.hpp" 
#include "../scr_engine.hpp" 
#include "link.hpp"
#include "sym/symbol_operators.hpp"
#include "sym/boolean_operators.hpp"
#include "sym/result.hpp"
#include "lang/render.hpp"

using namespace VN;
using namespace SYM;

bool StarAgent::IsStatemental() const
{
	if( !restriction )
		return false;
	auto agent = TryAsAgentConst(restriction);
	if( agent )
		return agent->IsStatemental();
	return restriction->IsStatemental(); 
}


Syntax::Validity StarAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	FTRACE("Star restriction is ")(restriction)("\n");
	if( !restriction )
		return Validity::uncertain;
	return restriction->GetValidityWhenPointerIs( archetype );
}


shared_ptr<PatternQuery> StarAgent::GetPatternQuery() const
{
    auto pq = make_shared<PatternQuery>();
    if( *GetRestriction() )
    {
        pq->RegisterMultiplicityLink( PatternLink(GetRestriction()) );
    }

    return pq;
}


SYM::Lazy<SYM::BooleanExpression> StarAgent::SymbolicNormalLinkedQuery(PatternLink keyer_plink) const
{
    if( ShouldGenerateCategoryClause(keyer_plink.GetPatternTreePtrInterface()) )
    {
        auto keyer_expr = MakeLazy<SymbolVariable>(keyer_plink);
        return MakeLazy<IsSubcontainerInCategoryOperator>(GetArchetypeNode(), keyer_expr);
    }
    else
    {
        return MakeLazy<BooleanConstant>(true);
    }    
}


void StarAgent::RunRegenerationQueryImpl( DecidedQueryAgentInterface &query,
                                          const SolutionMap *hypothesis_links,
                                          PatternLink keyer_plink,
                                          const XTreeDatabase *x_tree_db ) const
{ 
	(void)x_tree_db;
	
    // This agent has no normal links, so just do this to populate query
    XLink keyer_xlink = hypothesis_links->at(keyer_plink);
    INDENT("*");
    ASSERT(keyer_xlink);
                
    auto x_ci = dynamic_cast<ContainerInterface *>(keyer_xlink.GetChildTreePtr().get());
    auto x_sc = TreePtr<SubContainer>::DynamicCast(keyer_xlink.GetChildTreePtr());

    // Nodes must be a SubContainer, since * matches multiple things
    if( !( x_sc && x_ci ) )
        throw NotASubcontainerMismatch();
    
    // Check pre-restriction
    TRACE("StarAgent pre-res\n");
    for( const TreePtrInterface &xe : *x_ci )
    {
        if( !IsPreRestrictionMatch( (TreePtr<Node>)xe ) )
            throw PreRestrictionMismatch();
    }
     
    if( *GetRestriction() )
    {
        TRACE("StarAgent pattern, size is %d\n", x_ci->size());
        // Apply pattern restriction - will be at least as strict as pre-restriction
        query.RegisterMultiplicityNode( PatternLink(GetRestriction()), keyer_xlink.GetChildTreePtr() ); // Links into X
    }
}


Agent::ReplacePatchPtr StarAgent::GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                                        PatternLink me_plink, 
                                                        XLink key_xlink,
                                                        const SCREngine *acting_engine ) 
{
    INDENT("*");
    (void)kit;
    (void)me_plink;
    (void)acting_engine;
    ASSERT( key_xlink )("Star node appears in replace pattern but is not keyed, so it's probably missing from search pattern");
    TreePtr<Node> key_node = key_xlink.GetChildTreePtr();
    
    // Key needs to implement ContainerInterface
    ContainerInterface *key_container = dynamic_cast<ContainerInterface *>(key_node.get());
    ASSERT( key_container )("Star node ")(*this)(" keyed to ")(*key_node)(" which should implement ContainerInterface");  
    
    // Make a subcontainer of the corresponding type
    TreePtr<SubContainer> dest;
    if( dynamic_cast<SequenceInterface *>(key_container) )
        dest = MakeTreeNode<SubSequence>();
    else if( dynamic_cast<CollectionInterface *>(key_container) )
        dest = MakeTreeNode<SubCollection>();
    else
        ASSERT(0)("Please add new kind of container");
    
    list<Agent::ReplacePatchPtr> child_commands;
    auto dest_zone = FreeZone::CreateSubtree(dest);

    TRACE("Walking container length %d\n", key_container->size() );
    ContainerInterface *dest_container = dynamic_cast<ContainerInterface *>(dest.get());
    for( const TreePtrInterface &key_elt : *key_container )
    {
        ContainerInterface::iterator dest_it = dest_container->insert( Mutator::MakePlaceholder() );
        dest_zone.AddTerminus( Mutator::CreateFreeContainer(dest, dest_container, dest_it) );    

        auto child_zone = TreeZone::CreateSubtree(XLink(&key_elt) );
        child_commands.push_back( make_shared<TreePatch>(child_zone) );
    }

    return make_shared<FreePatch>( dest_zone, move(child_commands) );    
}


Syntax::Production StarAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	// None of this is really true, star operates at whatever production is between 
	// the separators in a multiplicity, but never needs accomodations. 
	// Maybe we can do better eg by pulling together those productions.
	if( restriction )
		return Syntax::Production::PREFIX; 
	else
		return Syntax::Production::PRIMARY_EXPR; 
}


string StarAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	string s;
	TreePtr<Node> restriction{ *GetRestriction() };
	if( !restriction ) // A restriction establishes the kind of node
	{			
		if( policy.pointer_archetype && policy.pointer_archetype->IsType() )		 
			s += "⍑";				
	}		
	
	if( restriction )
		s += "☆" + renderer->DoRenderPreserve(restriction, surround_prod, policy);	
	else
		s += "★";

	return s;
}  


Graphable::NodeBlock StarAgent::GetGraphBlockInfo() const
{
    // The Star node appears as a small circle with a * character inside it. * is chosen for its role in 
    // filename wildcarding, which is semantically equiviant only when used in a Sequence.
    NodeBlock block;
    block.bold = true;
    block.title = "Star";
    block.symbol = "★";
    block.shape = "circle";
    block.block_type = Graphable::NODE_SHAPED;
    block.node = GetPatternPtr();
    if( *GetRestriction() )
    {
        auto link = make_shared<Graphable::Link>( dynamic_cast<Graphable *>(GetRestriction()->get()), 
                                                  list<string>{},
                                                  list<string>{},
                                                  phase,
                                                  GetRestriction() );
        block.item_blocks.push_back( { "restriction", 
                                      "", 
                                      false,
                                      { link } } );
    }
    return block;
}
 

bool StarAgent::IsSubContainer() const 
{
	return true; 
}


unique_ptr<BooleanResult> StarAgent::IsSubcontainerInCategoryOperator::Evaluate( const EvalKit &kit,
                                                                                 list<unique_ptr<SymbolicResult>> &&op_results ) const
{
	(void)kit;
    ASSERT( op_results.size()==1 );        
    unique_ptr<SymbolicResult> ra = SoloElementOf(move(op_results));

    if( !ra->IsDefinedAndUnique() )
        return make_unique<BooleanResult>( false );

    auto x_ci = dynamic_cast<ContainerInterface *>(ra->GetOnlyXLink().GetChildTreePtr().get());
    auto x_sc = TreePtr<SubContainer>::DynamicCast(ra->GetOnlyXLink().GetChildTreePtr());

    // Nodes must be a SubContainer, since * matches multiple things
    if( !( x_sc && x_ci ) )
        return make_unique<BooleanResult>( false );
    
    // Check pre-restriction
    bool matches = true;
    for( const TreePtrInterface &xe : *x_ci )
        matches = matches & archetype_node->IsSubcategory( *(TreePtr<Node>)xe );            

    return make_unique<BooleanResult>( matches );
}                                   

         
string StarAgent::IsSubcontainerInCategoryOperator::RenderNF() const
{
    return "SubcontainerCAT<" + archetype_node->GetTypeName() + ">(" + a->Render() + ")"; 
}

