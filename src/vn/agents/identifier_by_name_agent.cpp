#include "identifier_by_name_agent.hpp"
#include "tree/cpptree.hpp"
#include "vn/agents/agent.hpp"
#include "vn/agents/standard_agent.hpp"
#include "vn/scr_engine.hpp"
#include "vn/search_replace.hpp"
#include "vn/link.hpp"
#include "vn/lang/render.hpp"
#include "vn/sym/result.hpp"
#include "vn/sym/lazy_eval.hpp"
#include "vn/sym/boolean_operators.hpp"
#include "vn/sym/symbol_operators.hpp"
#include "vn/sym/set_operators.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.location.hpp"

using namespace CPPTree;

//---------------------------------- IdentifierByNameAgent ------------------------------------    

TreePtr<Node> IdentifierByNameAgent::TryMakeFromDestignatedType( string type_ns, string type_name )
{
#define NODE(NS, NAME) \
	if( #NS==type_ns && "Specific" #NAME "Identifier"==type_name ) \
		return MakeTreeNode<Specific##NAME##IdentifierByNameAgent>(); \
	else
#include "tree/identifier_names.inc"	
#undef NODE
		return nullptr;
}	


TreePtr<Node> IdentifierByNameAgent::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Identifier-by-name requires one argument");

	auto format_node = TreePtr<CPPTree::SpecificString>::DynamicCast(SoloElementOf(args)); // TODO could this be printf-like, like id builder?
	if( !format_node )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Identifier-by-name's argument must be a string but got " + args.front()->Syntax::MyBestErrName() );
	name = format_node->GetString();
	
	return TreePtr<Node>( shared_from_this() );	
}


SYM::Lazy<SYM::BooleanExpression> IdentifierByNameAgent::SymbolicNormalLinkedQueryPRed(PatternLink keyer_plink) const
{
    auto keyer_expr = SYM::MakeLazy<SYM::SymbolVariable>(keyer_plink);   
    return SYM::MakeLazy<IsIdentifierNamedOperator>(this, name, keyer_expr);
}


IdentifierByNameAgent::IsIdentifierNamedOperator::IsIdentifierNamedOperator( const IdentifierByNameAgent *iba_,
                                                                             string name_,
                                                                             shared_ptr<SYM::SymbolExpression> a_ ) :
    iba( iba_ ),
    a( a_ ),
    name( name_ )
{    
}                                                


shared_ptr<SYM::PredicateOperator> IdentifierByNameAgent::IsIdentifierNamedOperator::Clone() const
{
    return make_shared<IsIdentifierNamedOperator>( iba, name, a );
}


list<shared_ptr<SYM::SymbolExpression> *> IdentifierByNameAgent::IsIdentifierNamedOperator::GetSymbolOperandPointers()
{
    return { &a };
}


unique_ptr<SYM::BooleanResult> IdentifierByNameAgent::IsIdentifierNamedOperator::Evaluate( const EvalKit &kit,
                                                                                           list<unique_ptr<SYM::SymbolicResult>> &&op_results ) const 
{
	(void)kit;
    ASSERT( op_results.size()==1 );        
    unique_ptr<SYM::SymbolicResult> ra = SoloElementOf(move(op_results));
    if( !ra->IsDefinedAndUnique() )
        return make_unique<SYM::BooleanResult>( false );
    
    TreePtr<Node> base_x = ra->GetOnlyXLink().GetChildTreePtr(); // TODO dynamic_pointer_cast support for TreePtrInterface #27
    if( auto si_x = DynamicTreePtrCast<CPPTree::SpecificIdentifier>(base_x) )
    {
        TRACE("Comparing ")(si_x->GetIdentifierName())(" with ")(name);
        if( si_x->GetIdentifierName() == name )
        {
            TRACE(" : same\n");
            return make_unique<SYM::BooleanResult>( true );
        }
        TRACE(" : different\n");
    }
    return make_unique<SYM::BooleanResult>( false );
}


shared_ptr<SYM::SymbolExpression> IdentifierByNameAgent::IsIdentifierNamedOperator::TrySolveFor( const SolveKit &kit, shared_ptr<SYM::SymbolVariable> target ) const
{
    pair<TreePtr<Node>, TreePtr<Node>> range_nodes = iba->GetBounds( name );
    auto lower = make_shared<SYM::SymbolConstant>( range_nodes.first );
    auto upper = make_shared<SYM::SymbolConstant>( range_nodes.second );
    auto r = make_shared<SYM::AllInSimpleCompareRangeOperator>( lower, BoundingRole::NONE, true, upper, BoundingRole::NONE, true );
    return a->TrySolveForToEqual( kit, target, r );
}                                                                                                                                             
                                              
                                              
Orderable::Diff IdentifierByNameAgent::IsIdentifierNamedOperator::OrderCompare3WayCovariant( const Orderable &right, 
                                                                                             OrderProperty order_property ) const 
{
	(void)order_property;
    auto &r = GET_THAT_REFERENCE(right);
    return name.compare(r.name);
}  


string IdentifierByNameAgent::IsIdentifierNamedOperator::RenderNF() const
{
    return a->Render() + " ≅ '" + name + "'"; 
}


SYM::Expression::Precedence IdentifierByNameAgent::IsIdentifierNamedOperator::GetPrecedenceNF() const
{
    return Precedence::COMPARE;
}


Syntax::Production IdentifierByNameAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::PRIMARY_EXPR;
}


string IdentifierByNameAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
    (void)renderer;
	(void)surround_prod;
	(void)policy;
	string s = "⊛Specific" + GetIdentifierSubTypeName() + "Identifier";
	s += "(\"" + name;
	s += "\")";
	return s;
} 
  
    
string IdentifierByNameAgent::GetDesignationNameHint() const
{
	return name;
} 


bool IdentifierByNameAgent::IsDesignationNamedIdentifier() const
{
	return true;
}


bool IdentifierByNameAgent::IsFixedType() const
{
    return true;
} 


Graphable::NodeBlock IdentifierByNameAgent::GetGraphBlockInfo() const
{
    // The IdentifierByNameBase node appears as a trapezium (rectangle narrower at the top) with
    // the string that must be matched inside it.
    // TODO indicate whether it's matching instance, label or type identifier
    // Update: PreRestriction indicator seems to be doing that now
    NodeBlock block;
    block.bold = true;
    block.title = "⊛" + name;    
    block.shape = "trapezium";
    block.block_type = Graphable::NODE_SHAPED;
    block.node = GetPatternPtr();
    return block;
}


bool IdentifierByNameAgent::IsStatemental() const
{
	return false; // None of the identifiers are statemental (not even label id, which requires a : to be a statement)
}

//---------------------------------- SpecificAssetIdentifierByNameAgent ------------------------------------    

pair<TreePtr<Node>, TreePtr<Node>> SpecificAssetIdentifierByNameAgent::GetBounds( string name ) const
{
    TreePtr<Node> minimus = MakeTreeNode<SpecificAssetIdentifier>( name, Orderable::BoundingRole::MINIMUS );
    TreePtr<Node> maximus = MakeTreeNode<SpecificAssetIdentifier>( name, Orderable::BoundingRole::MAXIMUS );
    return make_pair( minimus, maximus );
}


string SpecificAssetIdentifierByNameAgent::GetIdentifierSubTypeName() const
{
	return "Asset";
}  


Syntax::Validity SpecificAssetIdentifierByNameAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<AssetIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- SpecificTypeIdentifierByNameAgent ------------------------------------    

pair<TreePtr<Node>, TreePtr<Node>> SpecificTypeIdentifierByNameAgent::GetBounds( string name ) const
{
    TreePtr<Node> minimus = MakeTreeNode<SpecificTypeIdentifier>( name, Orderable::BoundingRole::MINIMUS );
    TreePtr<Node> maximus = MakeTreeNode<SpecificTypeIdentifier>( name, Orderable::BoundingRole::MAXIMUS );
    return make_pair( minimus, maximus );
}


string SpecificTypeIdentifierByNameAgent::GetIdentifierSubTypeName() const
{
	return "Type";
}  


Syntax::Validity SpecificTypeIdentifierByNameAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<TypeIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- SpecificLabelIdentifierByNameAgent ------------------------------------    

pair<TreePtr<Node>, TreePtr<Node>> SpecificLabelIdentifierByNameAgent::GetBounds( string name ) const
{
    TreePtr<Node> minimus = MakeTreeNode<SpecificLabelIdentifier>( name, Orderable::BoundingRole::MINIMUS );
    TreePtr<Node> maximus = MakeTreeNode<SpecificLabelIdentifier>( name, Orderable::BoundingRole::MAXIMUS );
    return make_pair( minimus, maximus );
}


string SpecificLabelIdentifierByNameAgent::GetIdentifierSubTypeName() const
{
	return "Label";
}  


Syntax::Validity SpecificLabelIdentifierByNameAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<LabelIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- SpecificPreprocessorIdentifierByNameAgent ------------------------------------    

pair<TreePtr<Node>, TreePtr<Node>> SpecificPreprocessorIdentifierByNameAgent::GetBounds( string name ) const
{
    TreePtr<Node> minimus = MakeTreeNode<SpecificPreprocessorIdentifier>( name, Orderable::BoundingRole::MINIMUS );
    TreePtr<Node> maximus = MakeTreeNode<SpecificPreprocessorIdentifier>( name, Orderable::BoundingRole::MAXIMUS );
    return make_pair( minimus, maximus );
}


string SpecificPreprocessorIdentifierByNameAgent::GetIdentifierSubTypeName() const
{
	return "Preprocessor";
}  


Syntax::Validity SpecificPreprocessorIdentifierByNameAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<PreprocessorIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}
