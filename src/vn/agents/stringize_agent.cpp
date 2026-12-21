#include "stringize_agent.hpp"
#include "tree/cpptree.hpp"
#include "vn/agents/agent.hpp"
#include "vn/agents/standard_agent.hpp"
#include "vn/scr_engine.hpp"
#include "vn/search_replace.hpp"
#include "vn/link.hpp"
#include "vn/lang/render.hpp"

// Not pulling in SYM because it clashes with CPPTree
//using namespace SYM;
using namespace CPPTree;

//---------------------------------- StringizeAgent ------------------------------------    

TreePtr<Node> StringizeAgent::BuildNewSubtree(const SCREngine *acting_engine)
{
    PatternLink source_plink(&source);
    TreePtr<Node> new_identifier = source_plink.GetChildAgent()->BuildForBuildersAnalysis(source_plink, acting_engine);
    return MakeTreeNode<CPPTree::SpecificString>( new_identifier->GetIdentifierName() ); 
}


Syntax::Production StringizeAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::PREFIX;
}


string StringizeAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	(void)surround_prod;
	return "§" + renderer->DoRender( &source, Syntax::Production::PREFIX, policy );
} 

    
string StringizeAgent::GetDesignationNameHint() const
{
	return "stringized_"+source->GetDesignationNameHint(); 
} 


bool StringizeAgent::IsFixedType() const
{
    return true;
} 


Graphable::NodeBlock StringizeAgent::GetGraphBlockInfo() const
{
    NodeBlock block;
    block.bold = true;
    block.title = "Stringize"; 
    block.symbol = "§";
    block.shape = "parallelogram";    
    block.block_type = Graphable::NODE_SHAPED;
    block.node = GetPatternPtr();
    block.item_blocks = Node::GetSubblocks(const_cast<TreePtr<Node> *>(&source), phase);
    return block;
}


bool StringizeAgent::IsStatemental() const
{
	return false; // Stringize returns a string, which is expressional
}


Syntax::Validity StringizeAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<CPPTree::String>();
	return example->GetValidityWhenPointerIs( archetype );
}
