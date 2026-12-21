#ifndef BUILD_IDENTIFIER_AGENT_HPP
#define BUILD_IDENTIFIER_AGENT_HPP

#include "vn/agents/relocating_agent.hpp"
#include "helpers/transformation.hpp"
#include "vn/agents/star_agent.hpp"
#include "vn/agents/builder_agent.hpp"
#include "vn/sym/expression.hpp"

using namespace VN;

namespace CPPTree
{
	class SpecificIdentifier;
	class AssetIdentifier;
	class TypeIdentifier;
	class LabelIdentifier;
	class PreprocessorIdentifier;
};

/// Make an identifer based on an existing set, `sources` and a printf
/// format string, `format`. The new identfier is named using
/// `sprintf( format, sources[0].name, source[1].name, etc )`
/// You must key the source identifier to somehting in the search pattern (so it
/// will get substitued to the real Specific identifier found in the tree) and
/// you may couple the `BuildIdentifierAgent` in the replace pattern if you need
/// to specify it in more than one place. Note that `BuildIdentifierAgent` is stateless
/// and cannot therefore keep track of uniqueness - you'll get a new one each time
/// and must rely on a replace coupling to get multiple reference to the same
/// new identifier. Rule is: ONE of these per new identifier. 
/// `flags` permits special behaviour when nonzero, as follows.
/// `BYPASS_WHEN_IDENTICAL` means if all the names of the source nodes are the
/// same, that name is used. This reduces verbosity and is a good fit when
/// in some sense you are "merging" objects with identifiers.
struct BuildIdentifierAgent : public virtual BuilderAgent    
{
	static TreePtr<Node> TryMakeFromDestignatedType( string type_ns, string type_name );

    BuildIdentifierAgent( string s ) : format(s) {}
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;

    TreePtr<Node> BuildNewSubtree(const SCREngine *acting_engine) final;
    string GetNewName(const SCREngine *acting_engine);
    virtual TreePtr<CPPTree::SpecificIdentifier> BuildSpecificIdentifier( string name ) const = 0;

	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const override;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;
    string GetDesignationNameHint() const final;
	bool IsDesignationNamedIdentifier() const final;
    bool IsFixedType() const final;    
    virtual string GetIdentifierSubTypeName() const = 0;
    NodeBlock GetGraphBlockInfo() const final;
	bool IsStatemental() const override;

    Sequence<Node> sources;
    string format;
};


struct BuildSpecificAssetIdentifierAgent : Special<CPPTree::AssetIdentifier>,                             
                                      BuildIdentifierAgent
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    BuildSpecificAssetIdentifierAgent( string s="" ) : BuildIdentifierAgent(s) {}

private:    
    TreePtr<CPPTree::SpecificIdentifier> BuildSpecificIdentifier( string name ) const final;
    string GetIdentifierSubTypeName() const final;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
};


struct BuildSpecificTypeIdentifierAgent : Special<CPPTree::TypeIdentifier>,                             
                                  BuildIdentifierAgent
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    BuildSpecificTypeIdentifierAgent( string s="" ) : BuildIdentifierAgent(s) {}

private:
    TreePtr<CPPTree::SpecificIdentifier> BuildSpecificIdentifier( string name ) const final;
    string GetIdentifierSubTypeName() const final;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;    
};


struct BuildSpecificLabelIdentifierAgent : Special<CPPTree::LabelIdentifier>,                             
                                   BuildIdentifierAgent
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    BuildSpecificLabelIdentifierAgent( string s="" ) : BuildIdentifierAgent(s) {}

private:
    TreePtr<CPPTree::SpecificIdentifier> BuildSpecificIdentifier( string name ) const final;
    string GetIdentifierSubTypeName() const final;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
};


struct BuildSpecificPreprocessorIdentifierAgent : Special<CPPTree::PreprocessorIdentifier>,                             
                                         BuildIdentifierAgent
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    BuildSpecificPreprocessorIdentifierAgent( string s="" ) : BuildIdentifierAgent(s) {}

private:
    TreePtr<CPPTree::SpecificIdentifier> BuildSpecificIdentifier( string name ) const final;
    string GetIdentifierSubTypeName() const final;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
};

#endif
