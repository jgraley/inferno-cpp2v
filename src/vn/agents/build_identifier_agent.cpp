#include "build_identifier_agent.hpp"
#include "tree/cpptree.hpp"
#include "agents/agent.hpp"
#include "scr_engine.hpp"
#include "search_replace.hpp"
#include "link.hpp"
#include "lang/render.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.location.hpp"

// Not pulling in SYM because it clashes with CPPTree
//using namespace SYM;
using namespace CPPTree;

//---------------------------------- BuildIdentifierAgent ------------------------------------    

TreePtr<Node> BuildIdentifierAgent::TryMakeFromDestignatedType( string type_ns, string type_name )
{
#define NODE(NS, NAME) \
	if( #NS==type_ns && "Specific" #NAME "Identifier"==type_name ) \
		return MakeTreeNode<BuildSpecific##NAME##IdentifierAgent>(); \
	else
#include "tree/identifier_names.inc"	
#undef NODE
		return nullptr;
}	


TreePtr<Node> BuildIdentifierAgent::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	// Deal with args
	if( args.empty() )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Identifier builder requires at least one argument");

	auto format_node = TreePtr<CPPTree::SpecificString>::DynamicCast(args.front());
	if( !format_node )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Identifier builder's first argument must be a format string but got " + args.front()->Syntax::MyBestErrName() );
	format = format_node->GetString();
	args.pop_front();

	for( TreePtr<Node> src : args )
	{
		if( !TreePtr<CPPTree::Identifier>::DynamicCast(src) )
			throw YY::VNLangParser::syntax_error(
				any_cast<YY::VNLangParser::location_type>(loc),
				"Supplied argument is not an identifier: "+src->Syntax::MyBestErrName() );
		sources.insert( src );	
	}

	return TreePtr<Node>( shared_from_this() );	
}

TreePtr<Node> BuildIdentifierAgent::BuildNewSubtree(const SCREngine *acting_engine)
{
	string s = GetNewName(acting_engine);
	if( s.size() > 40 )
		s = s.substr(0, 35)+"_ETC"; // See #916
    return BuildSpecificIdentifier( s ); 
}


string BuildIdentifierAgent::GetNewName(const SCREngine *acting_engine)
{
    INDENT("B");
    vector<string> vs;
    bool all_same = true;
    for( TreePtrInterface &source : sources )
    {
        ASSERT( source );
        // We have a child identifier - let replace algorithm run in the expectation it will
        // get subsitituted with a SpecificIdentifier from the original program tree
        PatternLink source_plink(&source);
		TRACE("Begin SoftMakeIdentifier recurse for \"")(format)("\"\n");
        TreePtr<Node> param = source_plink.GetChildAgent()->BuildForBuildersAnalysis(source_plink, acting_engine);
        TRACE("End SoftMakeIdentifier recurse\n");
        ASSERT( param );
        string s;
        if( auto si = DynamicTreePtrCast<SpecificIdentifier>( param ) )
		    s = si->GetIdentifierName();
		else if( auto ss = DynamicTreePtrCast<SpecificString>( param ) )
			s = ss->GetString();
		else
			ASSERT(false)("Unacceptable parameter to BuildIdentifierAgent: ")(param);
		   
        vs.push_back( s );
    }

    ASSERT( !format.empty() ); // Format string is now required - so can be understood as similar to printf

    // Use sprintf to build a new identifier based on the found one. Obviously %s
    // becomes the old identifier's name.
    switch( vs.size() )
    {
        case 0:
            return SSPrintf( format.c_str() );
        case 1:
            return SSPrintf( format.c_str(), vs[0].c_str() );
        case 2:
            return SSPrintf( format.c_str(), vs[0].c_str(), vs[1].c_str() );
        default:
            ASSERTFAIL("Please add more cases to GetNewName()");
    }
}


Syntax::Production BuildIdentifierAgent::GetAgentProduction( const VN::RendererInterface *, Syntax::Policy ) const
{
	return Syntax::Production::PRIMARY_EXPR;
}


string BuildIdentifierAgent::GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const
{
	string s = "⧇Specific" + GetIdentifierSubTypeName() + "Identifier"; 
	(void)surround_prod;

	// List the sources as a pseudo-item
	list<string> ls;

	ASSERT( !format.empty() )("Format string is now required for id builder, which resembles printf()");
	ls.push_back( "\"" + format + "\"" ); // quotes to diambiguate from % as modulo

	Sequence<Node> scopy = sources;
	for( TreePtrInterface &source : scopy )
		ls.push_back( renderer->DoRender( &source, Syntax::Production::COMMA_SEP, policy ) );
		
	return s + Join( ls, ", ", "(", ")");
} 
  
    
string BuildIdentifierAgent::GetDesignationNameHint() const
{
	if( format.empty() )
	{
		string t = GetIdentifierSubTypeName();
		transform(t.begin(), t.end(), t.begin(), [](unsigned char c){ return tolower(c); });
		return "new_" + t;
	}
	
	vector<string> vs;
    for( TreePtrInterface & source : (const_cast<BuildIdentifierAgent *>(this))->sources )
		vs.push_back( ((TreePtr<Node>)source)->GetDesignationNameHint() );
	
    switch( vs.size() )
    {
        case 0:
            return SSPrintf( format.c_str() );
        case 1:
            return SSPrintf( format.c_str(), vs[0].c_str() );
        case 2:
            return SSPrintf( format.c_str(), vs[0].c_str(), vs[1].c_str() );
        default:
            ASSERTFAIL("Please add more cases to GetDesignationNameHint()");
	}
} 


bool BuildIdentifierAgent::IsDesignationNamedIdentifier() const
{
	return !format.empty(); // refuse if there's no format string at all
}


bool BuildIdentifierAgent::IsFixedType() const
{
    return true;
} 


Graphable::NodeBlock BuildIdentifierAgent::GetGraphBlockInfo() const
{
    // The BuildIdentifier node appears as a parallelogram (rectangle pushed to the side) with
    // the printf format string that controls the name of the generated identifier inside it.
    // TODO indicate whether it's building instance, label or type identifier
    NodeBlock block;
    block.bold = true;
    block.title = "⧇"+format; // text from program code, so use single quotes
    block.shape = "parallelogram";
    block.block_type = Graphable::NODE_SHAPED;
    block.node = GetPatternPtr();
    block.item_blocks = Node::GetSubblocks(const_cast<Sequence<Node> *>(&sources), phase);
    return block;
}


bool BuildIdentifierAgent::IsStatemental() const
{
	return false; // None of the identifiers are statemental (not even label id, which requires a : to be a statement)
}

//---------------------------------- BuildSpecificAssetIdentifierAgent ------------------------------------    

TreePtr<CPPTree::SpecificIdentifier> BuildSpecificAssetIdentifierAgent::BuildSpecificIdentifier(string format) const
{
    return MakeTreeNode<CPPTree::SpecificAssetIdentifier>( format ); 
}


string BuildSpecificAssetIdentifierAgent::GetIdentifierSubTypeName() const
{
	return "Asset";
}    


Syntax::Validity BuildSpecificAssetIdentifierAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<AssetIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- BuildSpecificTypeIdentifierAgent ------------------------------------    

TreePtr<CPPTree::SpecificIdentifier> BuildSpecificTypeIdentifierAgent::BuildSpecificIdentifier(string format) const
{
    return MakeTreeNode<CPPTree::SpecificTypeIdentifier>( format ); 
}


string BuildSpecificTypeIdentifierAgent::GetIdentifierSubTypeName() const
{
	return "Type";
}    


Syntax::Validity BuildSpecificTypeIdentifierAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<TypeIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- BuildSpecificLabelIdentifierAgent ------------------------------------    

TreePtr<CPPTree::SpecificIdentifier> BuildSpecificLabelIdentifierAgent::BuildSpecificIdentifier(string format) const
{
    return MakeTreeNode<CPPTree::SpecificLabelIdentifier>( format ); 
}


string BuildSpecificLabelIdentifierAgent::GetIdentifierSubTypeName() const
{
	return "Label";
}    


Syntax::Validity BuildSpecificLabelIdentifierAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<LabelIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}

//---------------------------------- BuildSpecificPreprocessorIdentifierAgent ------------------------------------    

TreePtr<CPPTree::SpecificIdentifier> BuildSpecificPreprocessorIdentifierAgent::BuildSpecificIdentifier(string format) const
{
    return MakeTreeNode<CPPTree::SpecificPreprocessorIdentifier>( format ); 
}


string BuildSpecificPreprocessorIdentifierAgent::GetIdentifierSubTypeName() const
{
	return "Preprocesor";
}    


Syntax::Validity BuildSpecificPreprocessorIdentifierAgent::GetValidityWhenPointerIs( TreePtr<Node> archetype ) const
{
	auto example = MakeTreeNode<PreprocessorIdentifier>();
	return example->GetValidityWhenPointerIs( archetype );
}
