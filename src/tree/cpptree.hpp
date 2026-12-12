#ifndef CPPTREE_HPP
#define CPPTREE_HPP

#include "include_clang_llvm.hpp"
#include "node/specialise_oostd.hpp"
#include "tree/type_data.hpp"

#include <string>

#define TIE_PP(TO) \
	Production GetMyProductionTerminal() const override { return TO::GetMyProductionTerminal(); } \
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override { return TO::GetRender(renderer, production, policy); } \
   	Token GetSignifierToken() const override { return TO::GetSignifierToken(); }


#define TIE_OFF_PP() TIE_PP(Syntax)



/// CPPTree namespace contains node definitions that represent elements of the C++ language
namespace CPPTree {

//////////////////////////// Underlying Node Types ////////////////////////////

/// Property is the base class for property nodes. 
/** Each kind of property has an
 intermediate which can represent any value of the property. Enumeration-like and
 bool-like are implemented by choosing one of a choice of empty nodes derived
 from the intermediate. Other properties that cannot be represented this way
 have a Specific<Foo> node that actually contains the datatype (eg int, string
 etc). The intermediates should be the target of SharedPtrs and may be used in
 search patterns. The actual tree nodes for a program should always be the leaf
 node type. 
 NOTE: we must come out of virtual inheritance before adding any data members, 
 whether they be child pointers or other data, see rule #915 */
struct Property : virtual Node 
{ 
    NODE_FUNCTIONS 
    virtual string GetColour() const { return "/set28/7"; }
   	string RenderScopeResolvingPrefix( VN::RendererInterface *renderer, Syntax::Policy policy );
};


/// A property with an optional keyword in the C syntax
struct Qualifier : Property
{
	NODE_FUNCTIONS
	
	// So if this is optional in the syntax, which final aka concrete node type is intended
	// when nothing is given in the syntax (note: intermediates are always wildcards)
	virtual TreePtr<Node> GetDefaultNode(TreePtr<Node>) const { ASSERTFAIL(); }
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    	
	Token GetSignifierToken() const override;
	Token GetExplicitToken() const override;
};


/// Variable initialiser or function body
/** This intermediate is used for an initial value for for a variable/object in
 which case it will be an Expression, or for the implementation of a Callable
 in which case it will be a Compound. For an uninitialised variable/object
 or a function declaration, it will be Uninitialised. */
struct Initialiser : virtual Node 
{ 
    NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *, Production, Policy ) override;
   	Token GetSignifierToken() const override;
};


/// an uninitialised Instance.
struct Uninitialised : Initialiser 
{ 
	NODE_FUNCTIONS_FINAL 
	
	Production GetMyProductionTerminal() const override;
}; 


/// Represents a statement as found inside a function body. 
/** Basically anything that ends with a ; inside a function body, as well as labels (which we consider as 
 statements in their own right). */
struct Statement : virtual Node 
{
	NODE_FUNCTIONS
    virtual string GetColour() const { return "/set28/2"; }    
    bool IsStatemental() const override;
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// An expression that computes a result value. 
/** Can be used anywhere a statement can, per C syntax rules. */
struct Expression : virtual Statement,
                    Initialiser 
{ 
    NODE_FUNCTIONS 
    virtual string GetColour() const { return "/set28/6"; }    
    bool IsStatemental() const override;
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// Any abstract data type
/** Any abstract data type including fundamentals, structs, function prototypes
 and user-named types. */
struct Type : virtual Node 
{ 
    NODE_FUNCTIONS 
        
    virtual string GetColour() const { return "/set28/3"; }    
   	Production GetMyProductionTerminal() const override;
	Production GetOperandInDeclaratorProduction() const override;   

	string GetRender( VN::RendererInterface *renderer, Production, Policy policy ) override;
	string UseAnonymousDeclarator(VN::RendererInterface *renderer, Production surround_prod, Policy policy);

	virtual string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                               Production object_prod, Production surround_prod, Policy policy,
                                               TreePtr<Node> constant );

    // Render a simple type only, no declarators
	virtual string GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy );    
	
	bool IsType() const override;

	Token GetExplicitToken() const override;
	Token GetIdByNameToken() const override;
	Token GetIdBuilderToken() const override;
	Token GetSignifierToken() const override;
};


/// A declaration specifies the creation of a TypeDeclaration or an Instance. 
/** Declaration can appear where statements can and also inside structs etc
 and at top level. */
struct Declaration : virtual Statement 
{ 
    NODE_FUNCTIONS 
        
   	struct NoAccessInstanceInAccessRecord : Unimplemented {};

    virtual string GetColour() const { return "/set28/1"; }
	virtual bool ShouldSplitInstance( Policy policy ) const;
	// TODO move into AccessDecl
	virtual list<string> ApplyAndRenderAccessSpec( TreePtr<Node> new_access, bool force, VN::RendererInterface *renderer, Policy policy ) const;
	Token GetExplicitToken() const;
};


// A declaration that maust appear before usages - i.e. not a label
struct AdvanceDecl : virtual Declaration 
{
	NODE_FUNCTIONS
	virtual list<string> RenderAccessSpec( VN::RendererInterface *renderer, Policy policy ) const;
	virtual list<string> RenderDispatch( VN::RendererInterface *renderer, Policy policy ) const;
};


/// A scope is any space in a program where declarations may appear. Declarations
/** are associated with the scope node but unordered. Scopes are used for name 
 * resolution during parse. */
struct Scope : virtual Node
{
    NODE_FUNCTIONS
    virtual string GetColour() const { return "/set28/4"; }
};


/// A scope in which we provide a collection of declarations.
struct DeclScope : virtual Scope
{
    NODE_FUNCTIONS
    Collection<Declaration> members; /// The declarations in this scope    
	TreePtr<Node> OnMembers( list<TreePtr<Node>> members, Location loc ) override;
};


/// One unit of code
/** Like a compilation unit but for VN. Does not have to be entire program.
 * It is considered a collection of declarations. main() would typically be a 
 * function instance somewhere in the collection, if included. */
struct CodeUnit : DeclScope 
{ 
	NODE_FUNCTIONS_FINAL
    bool IsStatemental() const override;
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
	TreePtr<Node> CreateDeclNode(Location loc) const override; 
};


/// Indicates that the node cannot be combinationalised
struct Uncombable : virtual Node 
{ 
	NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *, Production, Policy ) override;
   	Token GetSignifierToken() const override;
};

//////////////////////////// Identifiers etc ///////////////////////////////

/// Property node for any identifier
/** An Identifier is a name given to a user-defined entity within 
 the program (variable/object/function, user-defined type or
 label). In the inferno tree, these are fully scope resolved
 and are maintained as unique nodes so that the declaration
 and all usages all point to the same node, this preserving

 identity via topology. We store a string, but it isn't strictly 
 needed and there's no need to uniquify it (it's really just 
 a hint for users examining the output). */
struct Identifier : virtual Property 
{ 
    NODE_FUNCTIONS 
    virtual string GetColour() const { return "/set28/5"; }    
};

/// Property for a specific identifier, linked to by a particular Declaration
/** This is for unquoted strings, as opposed to String. Strictly,
 Inferno doesn't need to keep this data, but it helps
 to make renders and graphs clearer. Inferno will uniquify
 the name when rendering code. */
struct SpecificIdentifier : virtual Property
{ 
    NODE_FUNCTIONS
        
    SpecificIdentifier(); ///< default constructor, for making archetypes 
    SpecificIdentifier( string s, BoundingRole addr_bounding_role = BoundingRole::NONE ); ///< construct with a given name
    virtual shared_ptr<Cloner> Duplicate( shared_ptr<Cloner> p ); /// Overloaded duplication function for search&replace
    virtual bool IsLocalMatchCovariant( const Matcher &candidate ) const; /// Overloaded comparison for search&replace
    virtual Orderable::Diff OrderCompare3WayCovariant( const Orderable &right, 
                                                 OrderProperty order_property ) const; /// Overloaded comparison for SimpleCompare
	TreePtr<Node> TryGetDeclarer(const VN::RendererInterface *renderer) override;
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
    string GetIdentifierName() const override; /// This is relied upon to just return the identifier name 
    string GetDesignationNameHint() const override;
    bool IsDesignationNamedIdentifier() const override;	
	virtual string GetRenderWithoutScope( VN::RendererInterface *renderer, Policy policy );
	bool IsSpecificIdentifier() const override;
	
    string GetGraphName() const override;
    string GetTrace() const override;

    BoundingRole addr_bounding_role;
    string name; // TODO split this out into NamedIdentifier
};

/// Identifier for any Instance (variable or object or function)
struct AssetIdentifier : Identifier,
                            Expression 
{ 
    NODE_FUNCTIONS 
    virtual string GetColour() const { return Identifier::GetColour(); } // Identifier wins
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};
                               

/// Identifier for a specific Instance, linked to by a particular Declaration                           
struct SpecificAssetIdentifier : AssetIdentifier,
                                    SpecificIdentifier
{
    SpecificAssetIdentifier() {} ///< Default constructor
    SpecificAssetIdentifier( string s, BoundingRole addr_bounding_role = BoundingRole::NONE ) : 
        SpecificIdentifier(s, addr_bounding_role) {} ///< make identifier with the given name
    NODE_FUNCTIONS_FINAL    
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
	bool IsXstructorIdentifier(const VN::RendererInterface *renderer) override;
   	Token GetSignifierToken() const override;
};
                                                   

/// Identifier for any user defined type.
struct TypeIdentifier : Identifier,
                        Type 
{ 
    NODE_FUNCTIONS
    virtual string GetColour() const { return Identifier::GetColour(); } // Identifier wins
	Production GetMyProductionTerminal() const override;
   	Token GetSignifierToken() const override;
};

                           
/// Identifier for a specific user defined type, linked to by a particular Declaration.
struct SpecificTypeIdentifier : TypeIdentifier,
                                SpecificIdentifier
{
    SpecificTypeIdentifier() {} ///< Default constructor
    SpecificTypeIdentifier( string s, BoundingRole addr_bounding_role = BoundingRole::NONE ) : 
        SpecificIdentifier(s, addr_bounding_role) {} ///< make identifier with the given name
    NODE_FUNCTIONS_FINAL

	string GetRender( VN::RendererInterface *renderer, Production, Policy policy ) override;
	string GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// Associates an Expression with an AssetIdentifier. 
/** Basically a key-value pair of identifier and value. Use in Maps. */
struct IdValuePair : virtual Node 
{
    NODE_FUNCTIONS_FINAL
    TreePtr<AssetIdentifier> key; ///< the handle for this particular operand
    TreePtr<Expression> value; ///< the Expression for this operand
   
    virtual string GetColour() const { return "/set28/8"; }    
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;	

	// Sort-of a method on Collection<IdValuePair>
	static Sequence<Expression> SortMapById( Collection<IdValuePair> &id_value_map,
								     	     Sequence<Declaration> key_sequence );
	TreePtr<Node> OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location ) override;
};


struct Argumentation : virtual Node
{
    NODE_FUNCTIONS
    
    virtual string DirectRenderArgumentation(VN::RendererInterface *, Policy) { return ""; }
    virtual TreePtr<Argumentation> ConvertToSeqIfPolicyAllows(TreePtr<Expression>, VN::RendererInterface *, Policy) { return nullptr; }
};


/// A function call to specified function passing in specified arguments
struct MapArgumentation : Argumentation
{
    NODE_FUNCTIONS_FINAL	
	struct RefuseDueUndeclared : Refusal 
	{
		RefuseDueUndeclared(TreePtr<Node> which_) : which(which_) {}
		string What() const noexcept { return Refusal::What()+"("+Trace(which)+")"; }
		TreePtr<Node> which;
	};

	Collection<IdValuePair> arguments;
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string DirectRenderArgumentation(VN::RendererInterface *renderer, Policy policy) final;
    TreePtr<Argumentation> ConvertToSeqIfPolicyAllows(TreePtr<Expression> callee, VN::RendererInterface *, Policy) final;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// A regular function call whose arguments are given in sequence, so that a 
/// declaration is not needed. Good for eg library calls.
struct SeqArgumentation : Argumentation
{
    NODE_FUNCTIONS_FINAL
    Sequence<Expression> arguments; ///< Argumentation taken in order
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string DirectRenderArgumentation(VN::RendererInterface *renderer, Policy policy) final;
    TreePtr<Argumentation> ConvertToSeqIfPolicyAllows(TreePtr<Expression> callee, VN::RendererInterface *, Policy) final;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};  

//////////////////////////// Literals ///////////////////////////////

/// A property that can also be used as a literal in a program
/** These are also used as properties, so that we do not need to 
 duplicate literals and properties. */
struct Literal : Expression,
                 Property
{
    NODE_FUNCTIONS
    virtual string GetColour() const { return Expression::GetColour(); } // Expression wins
    virtual string GetName() const;
};

/// Intermediate property node that represents a string of any value.
struct String : Literal 
{ 
	NODE_FUNCTIONS 
	virtual string GetString() { ASSERTFAIL(); }
};

/// A string with a specific value 
/** Value must be filled in. 
 TODO could be a problem with memory management here or nearby. See
 comment in test harness in search_replace.cpp. */
struct SpecificString : String
{
    NODE_FUNCTIONS_FINAL
    SpecificString(); ///< default constructor, for making archetypes 
    SpecificString( string s ); /// Construct with a given STL string
    virtual bool IsLocalMatchCovariant( const Matcher &candidate ) const; /// Overloaded comparison for search&replace
    virtual Orderable::Diff OrderCompare3WayCovariant( const Orderable &right, 
                                                 OrderProperty order_property ) const; /// Overloaded comparison for SimpleCompare
    string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	Production GetMyProductionTerminal() const override;
	string GetString() final { return value; }

private:
    string value; ///< The string itself
};

/// Intermediate property node that represents a number of any value 
/** (anything you
 can do +, - etc on). */
struct Number : Literal { NODE_FUNCTIONS };

/// Intermediate property node that represents an integer of any value and signedness. 
struct Integer : Number { NODE_FUNCTIONS };

/// Property node for a specific integer value. 
/** We use LLVM's class for this, 
 so that we can deal with any size of number (so this can be used for
 large bit vectors). The LLVM object also stores the signedness. The
 value must always be filled in. */
struct SpecificInteger : Integer
{
    NODE_FUNCTIONS_FINAL
    SpecificInteger(); ///< default constructor, for making archetypes 
    SpecificInteger( llvm::APSInt i ); ///< Construct with an LLVM-style integer
    SpecificInteger( int i ); ///< Construct with a signed int
    SpecificInteger( int64_t i ); ///< Construct with a 64-bit int
    SpecificInteger( unsigned i ); ///< Construct with an unsigned int
    SpecificInteger( uint64_t i ); ///< Construct with a 64-bit unsigned int
    int64_t GetInt64() const;
    bool IsSigned() const;
    int64_t GetWidth() const;

    virtual bool IsLocalMatchCovariant( const Matcher &candidate ) const; /// Overloaded comparison for search&replace
    virtual Orderable::Diff OrderCompare3WayCovariant( const Orderable &right, 
                                                 OrderProperty order_property ) const; /// Overloaded comparison for SimpleCompare
    string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	Production GetMyProductionTerminal() const override;
	
private:
    llvm::APSInt value;    
};


/// Intermediate property node that represents a floating point number of any value. 
struct Float : Number { NODE_FUNCTIONS };


/// Property node for a specific floating point value.
/** We use LLVM's class for this, 
 so that we can deal with any representation convention. The value must 
 always be filled in. To determine the type, use llvm::getSemantics() */
struct SpecificFloat : Float, llvm::APFloat
{
    NODE_FUNCTIONS_FINAL
    SpecificFloat(); ///< default constructor, for making archetypes 
    SpecificFloat( llvm::APFloat v ); ///< Construct with an LLVM-style float
    virtual bool IsLocalMatchCovariant( const Matcher &candidate ) const; /// Overloaded comparison for search&replace
    virtual Orderable::Diff OrderCompare3WayCovariant( const Orderable &right, 
                                                 OrderProperty order_property ) const; /// Overloaded comparison for SimpleCompare
    string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
    Production GetMyProductionTerminal() const override;
};


/// Intermediate property node that represents either boolean value.
/** Note: BoolLiteral here is considered a noun, and in general Property/Literal
 intermediates are named using nouns. C.f. the Type node Boolean */
struct BoolLiteral : Literal 
{ 
	NODE_FUNCTIONS 
	string GetRender( VN::RendererInterface *, Production, Policy ) override;
	Production GetMyProductionTerminal() const override;
	Token GetSignifierToken() const override;
};


/// Property node for boolean value true 
struct True : BoolLiteral
{
    NODE_FUNCTIONS_FINAL
    string GetKeyword( Policy ) const override;
};


/// Property node for boolean value false 
struct False : BoolLiteral
{
    NODE_FUNCTIONS_FINAL
    string GetKeyword( Policy ) const override;
};

//////////////////////////// Declarations //////////////////////////// 

// General note about identifiers: in a valid program tree, there should
// be *one* Declaration node that points to the identifier and serves to 
// declare it. There should be 0 or more "users" that point to the
// identifier. 

/// Initialise a member from inside a constructor body
struct MemberInitialiser : Statement // TODO not a Statement, just virtual Node now
{
	NODE_FUNCTIONS_FINAL

	TreePtr<AssetIdentifier> member_id;
	TreePtr<Initialiser> initialiser;

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;	
	Token GetExplicitToken() const override;
};


/// All the member initialsiers needed for a member etc. Order in which objects are intialised is established here.
struct MembInitSeq : virtual Node 
{
	NODE_FUNCTIONS
	
	Sequence<MemberInitialiser> memb_inits;
	
	list<string> RenderMemberInits( VN::RendererInterface *renderer, Policy policy );	
	TreePtr<Node> OnMemberInits( list<TreePtr<Node>> memb_inits, Location loc ) override;
};


/// Property for a member function that may or may not be virtual.
struct Dispatch : Qualifier 
{ 
	NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	TreePtr<Node> GetDefaultNode(TreePtr<Node> type) const final; 
};


/// Property for a virtual member funciton
struct Virtual : Dispatch
{
    NODE_FUNCTIONS_FINAL
    string GetKeyword( Policy ) const override;
};


/// Property for a non-virtual member funciton
struct NonVirtual : Dispatch 
{ 
	NODE_FUNCTIONS_FINAL 

	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    	
};


/// Property for any access spec
/** Property for C++ access specifiers public, protected and private. AccessSpec
 represents any access spec, the subsequent empty nodes specify particular
 access specs. Inferno uses access specs for all Instance. Declaration
 in Record are as specified, Function parameters and external Declaration
 are Public, all others Private. It is anticipated that the access spec will
 control generated high-level interfaces. Note that we only specify access
 for physical things like instances. Abstract stuff like TypeDef are always
 considered Public. */
struct AccessSpec : Qualifier 
{ 
	NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	TreePtr<Node> GetDefaultNode(TreePtr<Node> type) const final;     
	Token GetSignifierToken() const override;
};


/// Property for public access
struct Public : AccessSpec 
{ 
	NODE_FUNCTIONS_FINAL 
	
    string GetKeyword( Policy ) const override;
};


/// Property for private access
struct Private : AccessSpec  
{ 
	NODE_FUNCTIONS_FINAL 
	
    string GetKeyword( Policy ) const override;
};


/// Property for protected access
struct Protected : AccessSpec  
{ 
	NODE_FUNCTIONS_FINAL 
	
    string GetKeyword( Policy ) const override;
};


/// Property that indicates whether some Instance is constant.
struct Permission : Qualifier 
{ 
	NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	TreePtr<Node> GetDefaultNode(TreePtr<Node> type) const final;     
};


/// Property indicating the Instance is constant
struct Const : Permission 
{ 
	NODE_FUNCTIONS_FINAL 
	
    string GetKeyword( Policy ) const override;
};


/// Property indicating the Instance is not constant
struct NonConst : Permission 
{ 
	NODE_FUNCTIONS_FINAL 

	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) final;    	
};


// TODO #853 put this in Instance, Indirection and New
// The idea is that we specify const not in the types, but in the nodes
// that permit an object to be reached for assignment or mutation.
struct View : virtual Node
{
	NODE_FUNCTIONS
    TreePtr<Type> type; ///< the Type of the instance, can be data or Callable type
    TreePtr<Permission> permission; ///< Is the field constant (ie only written by constructor)

	TreePtr<Node> OnPermission( TreePtr<Node> c, Location loc ) override;
};


/** Declares that some resource must be made available i.e. ROM/RAM, gates/flops etc. 
 *  No identifier is provided and hence no type. It will be used/invoked by compiler-generated
 *  code or a runtime eg SystemC runtime.
 */
struct Resource : virtual AdvanceDecl
{
	NODE_FUNCTIONS
	
    TreePtr<Initialiser> initialiser; ///< init value for data, body for Callable type
    TreePtr<Permission> permission; ///< is the instance constant (ie compile time value)? TODO move into Asset
    
	Resource();
	Production GetMyProduction(const VN::RendererInterface *, Policy policy) const override;    
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy ) override;
	// Extras like static, virtual, const come before the type (techically among them, but we don't support that)
	virtual list<string> RenderDeclSpecPre( VN::RendererInterface *renderer, Policy policy ) const;
	// Extras like override, final, const come after declarator
	virtual list<string> RenderDeclSpecPost( VN::RendererInterface *renderer, Policy policy );
	// Extras like member inits come before the initialiser
	virtual list<string> RenderInitPre( VN::RendererInterface *renderer, Policy policy );

	virtual bool ShouldSplitInstance( Policy ) const;

	virtual list<string> RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const;
	// The main type/declarator goes here, if using declarator syntax, otherwise some 
	// representation of the type and identifier that also disambiguates the declaration node.
	virtual list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const;

	TreePtr<Node> OnInitialiser( TreePtr<Node> init, Location loc ) override;
	TreePtr<Node> OnPermission( TreePtr<Node> c, Location loc ) override;

	Token GetSignifierToken() const override;
};

/** These have an identifier so that the asset can be used more generally (i.e. usages refer to the asset by identifier).
 There may not be a type - in some cases, we don't want to use a type to make pointers, 
 aggregates etc the declaration node itself is sufficient as a recipe for how to use the asset. 
 One use for such identifiers comes from the fact that VN is a resolved language - the identifier
 can be used to reflect the outcome of overload resolution etc. */
struct Asset : Resource
{
	NODE_FUNCTIONS

    TreePtr<AssetIdentifier> identifier; ///< acts as a handle for the instance, and holds its name only as a hint

    set<const TreePtrInterface *> GetDeclared() override { return { &identifier }; };
	virtual list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const;

	TreePtr<Node> OnIdentifier( TreePtr<Node> id, Location loc ) override;

	Token GetSignifierToken() const override;
};


/// Declaration of a variable, object or function with a type. It "instantiates" the type.
/** Instance represents a variable/object or a function. In case of function, type is a
 type under Callable and initialiser is a Compound (or Uninitialised for a function
 declaration). For a variable/object, type is basically anything else, and if there is
 an initialiser, it is an Expression or ConstructInitialiser. We allow init here for 
 various reasons including
 - it can be hard to know where to put stand-alone init for statics
 - C++ constructors tie init to declaration
 - Fits in with single-static-assignment style
 The instance node can go into a Declaration Collection or a Statement Sequence.
 The latter case is used where initialisaiton/construction demands ordering. It points
 to an AssetIdentifier, and all usages of the instance actually point to the
 AssetIdentifier. */
struct Instance : Asset
{
    NODE_FUNCTIONS
 
    // Note: the order here determines the ordering of declarations in rendered code
    TreePtr<Type> type; ///< the Type of the instance, can be data or Callable type

	bool ShouldSplitInstance( Policy policy ) const override;	
	list<string> RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
	list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
	TreePtr<Node> OnType( TreePtr<Node> type, Location loc ) override;
	Token GetSignifierToken() const override;
};


/// A variable or function with one instance across the entire program. 
/** This includes extern and static scope for globals. If a Global variable is Const, then it may be
 regarded as a compile-time constant. */
struct Global : Instance
{
    NODE_FUNCTIONS_FINAL
    
	list<string> RenderDeclSpecPre( VN::RendererInterface *renderer, Policy policy ) const override;
	bool ShouldSplitInstance( Policy policy ) const override;
};


struct AccessDecl : virtual AdvanceDecl 
{
	NODE_FUNCTIONS
    TreePtr<AccessSpec> access; ///< Is it accessible outside the current Scope?

	list<string> RenderAccessSpec( VN::RendererInterface *renderer, Policy policy ) const override;
	void OnInScope( shared_ptr<VN::ScopeGnomon> spg, Location loc ) override;
	TreePtr<Node> OnAccess( TreePtr<Node> as, Location loc ) override;
	TreePtr<Node> OnDebug( TreePtr<Node> as, Location loc ) override;
};


struct DispatchDecl : virtual AdvanceDecl 
{
    NODE_FUNCTIONS
    TreePtr<Dispatch> dispatch; ///< Is the member virtual?

	DispatchDecl();
	list<string> RenderDispatch( VN::RendererInterface *renderer, Policy policy ) const override;
	TreePtr<Node> OnDispatch( TreePtr<Node> d, Location loc ) override;
};


/// A non-static member Instance (function or variable)
/** A variable or function with one instance for each object of the containing class, ie
 non-static members. Functions have a "this" pointer. Note that access and permission
 are intended to control the generation of read/write lines for modules. This usage of
 Permission differs from that in Global, so we do not try to introduce a common intermediate.
 Note that static members are Global, not Member */
struct Member : Instance, AccessDecl, DispatchDecl
{
    NODE_FUNCTIONS_FINAL       
   	list<string> RenderDeclSpecPre( VN::RendererInterface *renderer, Policy policy ) const override;
	TreePtr<Node> OnStatic( Location loc ) override;
};


struct XStructor : AccessDecl, DispatchDecl 
{
	NODE_FUNCTIONS
	TreePtr<TypeIdentifier> record_id;

	bool IsDeclaredAsXstructor(TreePtr<Node>) const override;

	void OnInScope( shared_ptr<VN::ScopeGnomon> spg, Location loc );
};


struct Constructor : XStructor, Asset,
                     MembInitSeq
{
	NODE_FUNCTIONS_FINAL

    Collection<Declaration> params; // TODO be Parameter #803

	list<string> RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
	list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;	
	list<string> RenderInitPre( VN::RendererInterface *renderer, Policy policy ) override;
	bool ShouldSplitInstance( Policy ) const override;

	TreePtr<Node> OnParams( list<TreePtr<Node>> params, Location loc ) override;
};


struct Destructor : XStructor, Resource // TODO should be a Resource, not Asset
{
	NODE_FUNCTIONS_FINAL

	list<string> RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
	list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;	
	bool ShouldSplitInstance( Policy ) const override;
};


/// A local variable with automatic allocation
/** A variable with one instance for each *invocation* of a function, ie
    non-static locals. Safe across recursion. */
struct Local : Instance
{
    NODE_FUNCTIONS_FINAL
	TreePtr<Node> OnStatic( Location loc ) override;
};


/// A function parameter
/** Function parameters. Allocation is probably the same as automatic, unless 
 *  elided by function call optimsiations. */
struct Parameter : Instance
{
    NODE_FUNCTIONS_FINAL
};


/// A member of an enum
/** Enumerators are constant */
struct Enumerator : Instance
{
    NODE_FUNCTIONS_FINAL
    Enumerator();
    
	Syntax::Production GetMyProduction(const VN::RendererInterface *, Policy policy) const override;
	list<string> RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const override;
};


/// A local temp variable not preserved across function calls
/** A local variable with unspecified storage which may be used within a function but is not preserved
 across recursion or between calls (such a variable could safely be implemented as any of
 Global, Member or Local since it supports only those guarantees common to all). */
// TODO Really a local node, move out of here
// TODO inherit from Local
struct Temporary : Instance
{
    NODE_FUNCTIONS_FINAL
};


/// Node for a base class within a class declaration, specifies another class from which to inherit
struct Base : virtual Node
{
    NODE_FUNCTIONS_FINAL

    TreePtr<AccessSpec> access; ///< Can inherited members be accessed?
    TreePtr<TypeIdentifier> record; ///< what do we inherit? must refer to InheritanceRecord

    string GetColour() const override { return "/set28/1"; }
	Production GetMyProductionTerminal() const override;    
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    
};              


/// Identifier for a label that can be any label.
/** LabelIdentifier is an Expression as well as an Identifier so that
    it may be assigned to variables and used in ?: expressions as 
    supported in the gcc variable-label extenstion. Inferno tree
    does not require any representation of && or * - Labels
    and expressions may be mixed directly. */
struct LabelIdentifier : Identifier,
                         Expression 
{ 
    NODE_FUNCTIONS 
    virtual string GetColour() const { return Identifier::GetColour(); } // Identifier wins
	Production GetMyProductionTerminal() const override;    
	Token GetSignifierToken() const override;
	Token GetExplicitToken() const override;
};


/// Identifier for a specific label that has been declared somewhere.
struct SpecificLabelIdentifier : LabelIdentifier,
                                 SpecificIdentifier
{
    SpecificLabelIdentifier() {} ///< Default constructor
    SpecificLabelIdentifier( string s, BoundingRole addr_bounding_role = BoundingRole::NONE ) : 
        SpecificIdentifier(s, addr_bounding_role) {} ///< construct with initial name
    NODE_FUNCTIONS_FINAL
    
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy) override;    
};


/// Declaration of a label for switch, goto etc.
/** This node represents a label such as mylabel:
 It serves to declare the label; the identifier should be
 used for references. */
struct LabelDeclaration : Declaration, //TODO commonize with Case and Default
                          Uncombable
{
    NODE_FUNCTIONS_FINAL
    TreePtr<LabelIdentifier> identifier; ///< a handle for the label to be referenced elewhere
    
    virtual string GetColour() const { return Declaration::GetColour(); } // Declaration wins
    set<const TreePtrInterface *> GetDeclared() override { return { &identifier }; };
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	string GetKeyword( Policy ) const override;

	TreePtr<Node> OnIdentifier( TreePtr<Node> id, Location ) override;

	Token GetSignifierToken() const { return Declaration::GetSignifierToken(); }
	Token GetExplicitToken() const override;
};

//////////////////////////// Built-in Types ////////////////////////////

/** Types under Callable refer to a function's interface as seen by 
 caller and as used in eg function pointers (which is simply Pointer to
 the function type). To actually have a function, with a body, you need
 an Instance with type filled in to something derived from Callable. 
 Callable renders as a type, not a declarator.*/
// Note: callables that lack a return value should not use any kind
// of declarator form, because inevitably the signifier will look
// like a return value. For example: sc_thread foo() says that 
// foo is a Function returning an sc_thread. Actual thread is 
// sc_thread foo {...}
struct Callable : Type
{
    NODE_FUNCTIONS
    
	Production GetMyProductionTerminal() const override;	
	Production GetOperandInDeclaratorProduction() const override;
	virtual string UpdateDeclarator( VN::RendererInterface *renderer, string declarator, Policy policy, TreePtr<Node> constant );
    virtual string GetRenderParameterisation(VN::RendererInterface *renderer, Policy policy);
	Token GetSignifierToken() const override;
	TreePtr<Node> OnParams( list<TreePtr<Node>> params, Location loc ) override;
};


/// Anything that can be called and has parameters
/** Parameters are generated as a sequence of automatic variable/object 
 declarations (ie Instances) inside the Scope we derive from. */
struct CallableParams : Callable, Scope
{
    NODE_FUNCTIONS
    Collection<Declaration> params; // TODO be Parameter #803

	string GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy ) override;
    virtual string GetColour() const { return Callable::GetColour(); } // Callable wins
	TreePtr<Node> CreateDeclNode(Location loc) const override; 
    string GetRenderParameterisation(VN::RendererInterface *renderer, Policy policy) override;
	Token GetSignifierToken() const override;
	TreePtr<Node> OnParams( list<TreePtr<Node>> params, Location loc ) override;
};


/// Anything that can be called and has parameters and return value
struct CallableParamsReturn : CallableParams
{
    NODE_FUNCTIONS
    TreePtr<Type> return_type; ///< The return type

	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    	
	string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                       Production object_prod, Production surround_prod, Policy policy,
                                       TreePtr<Node> constant ) override;
	Token GetSignifierToken() const override;
};


/// Subroutine like in Basic, no params or return.
/** Note: Subroutine has *explicitly* no params or return, this may be relied upon
    in transformations that use Subroutine as a wildcard */
struct Subroutine : Callable 
{
    NODE_FUNCTIONS
};


/// A procedure like in pascal etc, params but no return value. 
/** Note: Procedure has *explicitly* no return, this may be relied upon
    in transformations that use Subroutine as a wildcard */
struct Procedure : CallableParams
{
    NODE_FUNCTIONS
};


/// A function like in C, Pascal; params and a single return value of the specified type.
struct Function : CallableParamsReturn
{
    NODE_FUNCTIONS_FINAL
};


/// This is the type of an array that contains the specified number of elements of the specified type.
struct Array : Type
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Type> element; ///< the element type
    TreePtr<Initialiser> size; ///< evaluates to the size or Uninitialised if not given eg []
   
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    	
	Production GetOperandInDeclaratorProduction() const override;
	string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                       Production object_prod, Production surround_prod, Policy policy,
                                       TreePtr<Node> constant ) final;	
};


/// Intermediate for indirect access to some type as specified
struct Indirection : Type
{
    NODE_FUNCTIONS
    TreePtr<Type> destination; ///< reaching an object of this type, indirectly
	TreePtr<Permission> permission;  ///< is the destination const?

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;    	
	Production GetOperandInDeclaratorProduction() const override;
	TreePtr<Node> OnPermission( TreePtr<Node> c, Location loc ) override;
};


/// A C/C++ pointer
struct Pointer : Indirection 
{ 
	NODE_FUNCTIONS_FINAL

	string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                       Production object_prod, Production surround_prod, Policy policy,
                                       TreePtr<Node> constant ) final;
};


/// A C++ reference
struct Reference : Indirection 
{ 
	NODE_FUNCTIONS_FINAL 

	string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                       Production object_prod, Production surround_prod, Policy policy,
                                       TreePtr<Node> constant ) final;
};


/// The pseudo-type void, disallowed in some circumstances as per C.
struct Void : Type 
{ 
	NODE_FUNCTIONS_FINAL 

	Production GetMyProductionTerminal() const override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
};

/// Boolean type. 
/** We support bool separately from 1-bit ints, at least for now.
 (note that (bool)2==true but (int:1)2==0)
 Note: Boolean here is considered an adjective, and in general Type
 nodes are named using adjectives. C.f. the Property/Literal intermediate BoolLiteral */
struct Boolean : Type 
{ 
	NODE_FUNCTIONS_FINAL 
	
	Production GetMyProductionTerminal() const override;	
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
};

/// Intermediate for any type that represents a number that you can eg add and subtract. 
struct Numeric : Type 
{ 
	NODE_FUNCTIONS 
	Production GetMyProductionTerminal() const override;
};

/// Type represents an integral (singed or unsigned) type. 
/** The total number of bits (including sign when signed, and 
 fractional if fixed-point) is given */
struct Integral : Numeric
{
    NODE_FUNCTIONS
    TreePtr<Integer> width;  ///< Number of bits, not bytes

	struct UnimplementedIntegralType : Unimplemented {};

	TreePtr<Node> OnSoloArg(TreePtr<Node> arg, Syntax::Location loc) override;

	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	
	string GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                       Production object_prod, Production surround_prod, Policy policy,
                                       TreePtr<Node> constant ) final;
	string GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy ) override;
	virtual bool IsSigned() { throw Unimplemented(); }
	Token GetSignifierToken() const override;
};

/// Type of a signed integer number (2's complement).
struct Signed : Integral 
{ 
	NODE_FUNCTIONS_FINAL 
	bool IsSigned() final { return true; }
	string GetKeyword( Policy ) const override;
};

/// Type of an unsigned integer number.
struct Unsigned : Integral 
{ 
	NODE_FUNCTIONS_FINAL
	bool IsSigned() final { return false; }
	string GetKeyword( Policy ) const override;
};	

/// Property for the details of any floating point behaviour
/** implying representation size and implementation. */
struct FloatSemantics : Property { NODE_FUNCTIONS };

/// Property for the details of a specific floating point behaviour
struct SpecificFloatSemantics : FloatSemantics
{
    NODE_FUNCTIONS_FINAL
    SpecificFloatSemantics(); ///< default constructor, for making archetypes 
    SpecificFloatSemantics( const llvm::fltSemantics *s ); /// Construct from LLVM's class
    virtual bool IsLocalMatchCovariant( const Matcher &candidate ) const; /// Overloaded comparison for search&replace
    virtual Orderable::Diff OrderCompare3WayCovariant( const Orderable &right, 
                                                 OrderProperty order_property ) const; /// Overloaded comparison for SimpleCompare
    operator const llvm::fltSemantics &() const; /// convert back to LLVM's class
    // TODO no render?
    const llvm::fltSemantics *value;
};    

/// Type of a floating point number.
struct Floating : Numeric 
{ 
    NODE_FUNCTIONS_FINAL
    TreePtr<FloatSemantics> semantics; ///< These are the semantics of the representation

	struct UnimplementedFloatingType : Unimplemented {};

	string GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy ) override;
}; 


/// Type of a variable that can hold a label. Similar to the GCC extension
/// for labels-in-variables but we use this type not void * (which is 
/// inconvenient for stataic analysis). To declare a conventional label
/// at a particular position, use LabelDeclaration.
struct Labeley : Type
{
    NODE_FUNCTIONS_FINAL   
    
	Production GetMyProductionTerminal() const override;	    
	string GetRenderTypeSpec( VN::RendererInterface *, Policy ) final;
};

//////////////////////////// User-defined Types ////////////////////////////

/// Intermediate declaration of a user defined type of any kind (struct, typedef etc).
/* The user type node is a declaration and goes into a declaration scope. It points
 to a TypeIdentifier, and all usages of the type actually point to the
 TypeIdentifier. TODO rename to TypeDecl or similar */
struct TypeDeclaration : AdvanceDecl 
{ 
    NODE_FUNCTIONS
    TreePtr<TypeIdentifier> identifier; ///< The handle to the type that has been declared
    set<const TreePtrInterface *> GetDeclared() override { return { &identifier }; };
	TreePtr<Node> OnIdentifier( TreePtr<Node> id, Location loc ) override;
};


/// Represents a typedef. 
/** Typedef is to the specified type. We do not expand these at parse, but try to retain
    them for as long as possible */
struct Typedef : TypeDeclaration
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Type> type; ///< emulate this type

	Production GetMyProductionTerminal() const override;	    
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;     
	Token GetSignifierToken() const override;
	TreePtr<Node> OnType( TreePtr<Node> type, Location loc ) override;
}; 


/// Intermediate for declaration of a struct, class, union or enum. 
/** The set of member Declaration (which will be Member
 or Global) is in the Scope. They can be variables/objects in all 
 cases and additionally Callable instances in Struct/Class. */
struct Record : TypeDeclaration,
                DeclScope // Member declarations go in here
{
    NODE_FUNCTIONS
       
    virtual string GetColour() const { return TypeDeclaration::GetColour(); } // TypeDeclaration wins
	any GetStartingScopeContext() const override;    
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;     
    virtual string RenderExtras(VN::RendererInterface *renderer, Production surround_prod, Policy policy); // class MyClass <here> { int a; ...
	virtual string RenderBody( VN::RendererInterface *renderer, Policy policy );
	Token GetSignifierToken() const override;

	virtual void UpdateContext( TreePtr<Node> node, any &context, Location loc );	
	TreePtr<Node> CreateDeclNode(Location loc) const override; 
};


/// A union, as per Record.
struct Union : Record 
{ 
	NODE_FUNCTIONS_FINAL 
	
	any GetStartingScopeContext() const override;    
    string GetKeyword( Policy ) const override;	
};


/// An Enumeration, as per record. 
/** We regard enumerations as static const variables, initialised as per 
 the given value. Values are always explicit. */
struct Enumeration : Record 
{ 
	NODE_FUNCTIONS_FINAL 
	any GetStartingScopeContext() const override;    
    string GetKeyword( Policy ) const override;
	string RenderBody( VN::RendererInterface *renderer, Policy policy ) override;	
	Token GetSignifierToken() const override;	
	TreePtr<Node> CreateDeclNode(Location loc) const override; 
};


/// A record that can inherit from other records and be inherited from. 
/** We add in a list of base class declarations. */
struct InheritanceRecord : Record
{
    NODE_FUNCTIONS

    Collection<Base> bases; ///< contains the InheritanceRecords from which we inherit   

    string RenderExtras(VN::RendererInterface *renderer, Production surround_prod, Policy policy) override;
	TreePtr<Node> OnBases( list<TreePtr<Node>> bases, Location loc ) override;
};


/// Struct as per InheritanceRecord
struct Struct : InheritanceRecord 
{ 
	NODE_FUNCTIONS_FINAL 
	
	any GetStartingScopeContext() const override;    
    string GetKeyword( Policy ) const override;
};


/// Class as per InheritanceRecord
struct Class : InheritanceRecord 
{ 
	NODE_FUNCTIONS_FINAL 
	
	any GetStartingScopeContext() const override;    
    string GetKeyword( Policy ) const override;
};

//////////////////////////// Expressions ////////////////////////////

/// An operator
//TODO maybe fix the number of operands for binop and unop categories.
struct Operator : Expression
{
    NODE_FUNCTIONS
};

// Intermediate categories of operators. We categorise based on
// topology, and commutative is considered topologically
// distinct from non-commutative.

/// An operator with a single operand
struct Unop : Operator 
{ 
	NODE_FUNCTIONS
    Sequence<Expression> operands; // TODO inherited from old hierarchy, now can just be a singualar member

	TreePtr<Node> OnSoloArg( TreePtr<Node> arg, Location loc ) override;
	// PostfixOp operators are treated like method calls, operand is regarded as object
	TreePtr<Node> OnObject( TreePtr<Node> object, Location ) override;
};


/// An operator with a single operand
struct PrefixOp : Unop 
{ 
	NODE_FUNCTIONS
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override; 
	Token GetSignifierToken() const override; 
	TreePtr<Node> OnObject( TreePtr<Node> object, Location loc ) override;
	TreePtr<Node> OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc ) override;
};


/// An operator with a single operand
struct PostfixOp : Unop 
{ 
	NODE_FUNCTIONS
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override; 
	Token GetSignifierToken() const override; 
};


/// An operator with two operands
struct Binop : Operator 
{ 
	NODE_FUNCTIONS 
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override; 
	virtual Association GetAssociation() const;
	virtual list<TreePtrInterface *> GetOperandsList();
	Token GetSignifierToken() const override;
};


/// An operator with two interchangable operands
struct CommutativeBinop : Binop 
{ 
	NODE_FUNCTIONS 
    Collection<Expression> operands; ///< the operands are here, order not preserved

	TreePtr<Node> OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc ) override;
	list<TreePtrInterface *> GetOperandsList() override;
};


/// An operator with two interchangable operands
struct NonCommutativeBinop : Binop 
{ 
	NODE_FUNCTIONS 
    Sequence<Expression> operands; ///< the operands are here, order preserved

	TreePtr<Node> OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc ) override;
	list<TreePtrInterface *> GetOperandsList() override;
};


/// An operator with two operands, that writes its result back to the first operand
struct AssignmentOperator : Binop 
{ 
	NODE_FUNCTIONS 

    Sequence<Expression> operands; ///< the operands are here, order preserved
	
	TreePtr<Node> OnObject( TreePtr<Node> object, Location ) override;
	TreePtr<Node> OnSoloArg( TreePtr<Node> arg, Location loc ) override;
	Production GetMyProductionTerminal() const override; 
	Association GetAssociation() const override;
	list<TreePtrInterface *> GetOperandsList() override;
	Token GetSignifierToken() const override;
};


// Use an include file to generate nodes for all the actual operators based on
// contents of operator_data.inc
#define PREFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
struct NODE : BASE \
{ \
	NODE_FUNCTIONS_FINAL \
	Production GetMyProductionTerminal() const override; \
	string GetKeyword( Policy ) const override; \
	Token GetSignifierToken() const override; \
}; \


#define POSTFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
struct NODE : BASE \
{ \
	NODE_FUNCTIONS_FINAL \
	Production GetMyProductionTerminal() const override; \
	string GetKeyword( Policy ) const override; \
	Token GetSignifierToken() const override; \
}; \


#define INFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
struct NODE : BASE \
{ \
	NODE_FUNCTIONS_FINAL \
	Production GetMyProductionTerminal() const override; \
	Association GetAssociation() const override; \
	string GetKeyword( Policy ) const override; \
	Token GetSignifierToken() const override; \
}; \

#include "operator_data.inc"


/// The termary ?: operator, signified by the first symbol, i.e. the ?
struct ConditionalOperator : Operator
{
	NODE_FUNCTIONS_FINAL
	TreePtr<Expression> condition;
	TreePtr<Expression> expr_then;
	TreePtr<Expression> expr_else;	
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	string GetKeyword( Policy ) const override; 
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location ) override;
	Token GetSignifierToken() const override; 
};


/// Subscripting on objects
struct Subscript : Operator
{
	NODE_FUNCTIONS_FINAL
	TreePtr<Expression> destination;
	TreePtr<Expression> index;	
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	TreePtr<Node> OnObject( TreePtr<Node> object, Location loc ) override;
	TreePtr<Node> OnSoloArg( TreePtr<Node> arg, Location loc ) override;
};


/// An array formed directly from elements which should all be the same type
struct ArrayInitialiser : Initialiser
{
	NODE_FUNCTIONS_FINAL	
    Sequence<Expression> elements; 
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location ) override;
   	Token GetSignifierToken() const override;
};


struct This : Operator
{
	NODE_FUNCTIONS_FINAL	
	
	Production GetMyProductionTerminal() const override;
    string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// Property indicating whether a New/Delete is global 
/** New/Delete is global if it has :: in
 front of it. This differentiates when placement args are given as follows:
 Global: must be one placement arg, it is address to construct at
 NonGlobal: all placement args go to a corresponding operator new which returns address to construct at */
struct Globality : Property { NODE_FUNCTIONS };


/// Property indicating ::new/::delete was used
struct IsGlobal : Globality { NODE_FUNCTIONS_FINAL }; 


/// Property indicating just new/delete, no :: was used
struct NonGlobal : Globality { NODE_FUNCTIONS_FINAL }; 


/// Property indicating whether a delete should delete an array.
/** Apologies for the tenuous grammar. */
struct DeleteArrayness : Property { NODE_FUNCTIONS };


/// Property indicating delete[] was used
struct DeleteArray : DeleteArrayness { NODE_FUNCTIONS_FINAL }; 


/// Property indicating delete, no []
struct DeleteNonArray : DeleteArrayness { NODE_FUNCTIONS_FINAL }; 


/// Node for the C++ new operator
/** gives all the syntactical elements required for allocation and initialisation */
struct New : Operator
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Type> type; ///< Type of object to be constructed
    TreePtr<Argumentation> placement_argumentation; ///< arguments for placement usage
	TreePtr<AssetIdentifier> constructor_id; // We use resolved constructors, so it has an identifier
    TreePtr<Argumentation> constructor_argumentation; ///< arguments to the constructor
    TreePtr<Globality> global; ///< whether placement is global

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
};


/// Node for C++ delete operator
struct Delete : Operator 
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> pointer; ///< pointer to object to delete
    TreePtr<DeleteArrayness> array; ///< whether array delete
    TreePtr<Globality> global; ///< whether global placement

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
};


/// Node for accessing an element in a record as in base.member
/** Note that the parser breaks down a->b into (*a).b which may
 be detected using a search pattern if desired. */
struct Lookup : Operator
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> object; ///< the Record instance we look in
    TreePtr<AssetIdentifier> member; ///< the member to find
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
	TreePtr<Node> OnObject( TreePtr<Node> object, Location loc ) override;
	TreePtr<Node> OnSoloArg( TreePtr<Node> arg, Location loc ) override;
};


/// Node for a c-style cast. 
// TODO C++ casts are not in here yet and C casts will be harmonised into whatever scheme I use for that.
struct Cast : Operator
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> operand; ///< the expression to cast
    TreePtr<Type> type; ///< the desired new type
	
	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
};


struct GoSub : Uncombable
{
    NODE_FUNCTIONS
    
    TreePtr<Expression> callee; ///< evaluates to the Callable Instance we must call	
	TreePtr<Node> OnObject( TreePtr<Node> object, Location loc ) override;    
};


struct Call : GoSub, Expression
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Argumentation> argumentation; 
	
	Production GetMyProductionTerminal() const override { ASSERTFAIL(); } // we implement GetMyProduction()
	// TODO drop GetMyProductionTerminal() because of this confusion

	Production GetMyProduction(const VN::RendererInterface *renderer, Policy policy ) const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
	TreePtr<Node> OnArgumentation( TreePtr<Node> argumentation_, Location loc ) override;
	Token GetSignifierToken() const override { throw UnimplementedToken(); }
};  


/// Operator that operates on data types as parameters. 
/** Where either is allowed we use the type one, since it's more concise. */
struct FuncOnType : Expression
{
    NODE_FUNCTIONS

    TreePtr<Type> argument; ///< This Type is an input operand 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;	
	Token GetSignifierToken() const override;
	TreePtr<Node> OnType( TreePtr<Node> type, Location loc ) override;
};


/// sizeof() a type
struct SizeOf : FuncOnType 
{ 
	NODE_FUNCTIONS_FINAL 
    string GetKeyword( Policy ) const override;	
}; 


/// alignof() a type
struct AlignOf : FuncOnType 
{ 
	NODE_FUNCTIONS_FINAL
    string GetKeyword( Policy ) const override;	
};

//////////////////////////// Statements ////////////////////////////

/// A sequence of statements in a scope that shall execute in sequence
/** Note that local declarations
 can go in the members of the Scope or in the statements (since Declaration
 derives from Statement). There is a sequence point between each statement. */
struct SequentialScope : virtual Statement
{
    NODE_FUNCTIONS

    Sequence<Statement> statements; ///< Can contain local declarations and code
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnStatements( list<TreePtr<Node>> statements, Location loc ) override;
	TreePtr<Node> CreateDeclNode(Location loc) const override; 
};


/// Declarations and Statements inside {} or begin/end. 
struct Compound : SequentialScope,  ///< Local declarations go in here (preferably)
                  Initialiser       ///< Can "initialise" a function (with the body) 
{
    NODE_FUNCTIONS_FINAL
	string GetKeyword( Policy ) const;

	TIE_PP(SequentialScope)
};                   


/// GCC extension for compound statements that return a value
/** The returned value is that returned by the last statement if it
    is an expresison. Otherwise evaluates to void */
struct StatementExpression : Expression, ///< Evaluates to whatever the last statement evaluates to
                             SequentialScope       ///< Local declarations go in here (preferably)
{
    NODE_FUNCTIONS_FINAL
    
    virtual string GetColour() const { return Expression::GetColour(); } // Expression wins    
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};                   


/// The return statement of a function
/** return_value is an Expression giving the return value or 
 Uninitialised if none is present. */
struct Return : Statement
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Initialiser> return_value; ///< return value or Uninitialised

	Return();
	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// A goto statement
/** inferno tree supports goto-a-variable because
 it is expected to be useful during sequential lowering (state-out).
 Therefore we do not directly require LabelIdentifier, but the Expression
 must evaluate to one. No * or && needed. */
struct Goto : Statement, Uncombable
{
    NODE_FUNCTIONS_FINAL
    // Dest is an expression for goto-a-variable support.
    // Ordinary gotos will have LabelDeclaration here.
    TreePtr<Expression> destination; ///< where to go to, expresison allowed

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// If statement
struct If : Statement
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> condition; ///< condition to test
    TreePtr<Statement> body;       ///< executes when true
    TreePtr<Statement> body_else;  ///< executes when false, can be Nop if no else clause

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
	TreePtr<Node> OnBody( TreePtr<Node> body, Location loc ) override;
	TreePtr<Node> OnElseBody( TreePtr<Node> body, Location loc ) override;
};


/// Designate a statement that may be broken out of
/** A "break" statement jumps out of the innermost one of these
    and then execution commences immediately after this statement.
    We must specify a body here; the break statement will be 
    within the body */
struct Breakable : Statement 
{
    NODE_FUNCTIONS
    TreePtr<Statement> body; ///< a break in here jumps to the end of here

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnBody( TreePtr<Node> body, Location loc ) override;
};


/// Any loop.
/** A "continue" statement jumps out of the innermost one of 
    these and goes to the bottom of the body. So this is effectively
    "Continuable". Our body is inherited from Breakable. */
struct Loop : Breakable { NODE_FUNCTIONS };


/// While loop
struct While : Loop, Uncombable
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> condition; ///< Tested before each iteration; false terminates immediately

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// Do loop (first iteration always runs)
struct Do : Loop, Uncombable // a do..while() construct 
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> condition; ///< Tested after each iteration; false terminates immediately

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// C-style for loop. 
struct For : Loop
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Statement>   initialisation; // Initialiser; use Nop if absent
    TreePtr<Expression> condition;      // Condition; use True if absent
    TreePtr<Expression> increment;      // Increment; use Nop if absent
    // Note: K&R has all three as expressions but init needs to be a statement
    // if we are to declare the loop variable there. OTOH if inc is a statement
    // then the grammar will want to produce a terminator ie `for(a;b;c;)`

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// Switch statement. 
/** Body (From Breakable) is just a statement scope - case labels
 and breaks are dropped into the sequence at the corresponding 
 positions. This caters for fall-throughs etc. Really just a 
 Compound with a goto-a-variable at the top and some mapping. */
struct Switch : Breakable
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> condition; ///< Evaluates to a value whose case we'll jump to

	Production GetMyProductionTerminal() const override;	
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// Intermediate for labels in a switch statement.
struct SwitchTarget : Statement 
{ 
	NODE_FUNCTIONS 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// Case label, supporting range extension in case useful for optimisation
struct RangeCase : SwitchTarget
{
    NODE_FUNCTIONS_FINAL
    // support gcc extension of case x..y:
    TreePtr<Expression> value_lo; ///< start of range, inclusive
    TreePtr<Expression> value_hi; ///< end of range, inclusive

	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
}; 


/// Case label
struct Case : SwitchTarget
{
    NODE_FUNCTIONS_FINAL
    TreePtr<Expression> value; ///< Switch jumps here when condition is this value

	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
	TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc ) override;
};


/// Default label in a switch statement
struct Default : SwitchTarget 
{ 
	NODE_FUNCTIONS_FINAL
	
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
};


/// Continue (to innermost Loop)
struct Continue : Statement, Uncombable 
{ 
	NODE_FUNCTIONS_FINAL 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
};


/// Break (from innermost Breakable)
struct Break : Statement 
{ 
	NODE_FUNCTIONS_FINAL 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
   	Token GetSignifierToken() const override;
};


/// Do nothing; these get optimised out where possible
struct Nop : Statement 
{ 
	NODE_FUNCTIONS_FINAL 

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
    string GetKeyword( Policy ) const override;	
};
  
//////////////////////////// Preprocessor stuff ////////////////////////////
// Mainly for invoking preprocessor macros defined by SystemC etc.

/// Name of a #defien macro or symbol. Cppreference.com calls these identifiers,
/// and we do want to uniquify them relative to all the other identifiers
/// beacuase shadowing here is confusing. As usual, if no declaration is 
/// found, uniqification is just a uniqueness check, because renaming is deemed unsafe.
struct PreprocessorIdentifier : Identifier
{ 
    NODE_FUNCTIONS 
	Production GetMyProductionTerminal() const override;    
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy ) override;
   	Token GetSignifierToken() const override;
};


/// Identifier for a specific label that has been declared somewhere.
struct SpecificPreprocessorIdentifier : PreprocessorIdentifier,
                                        SpecificIdentifier
{
    SpecificPreprocessorIdentifier() {} ///< Default constructor
    SpecificPreprocessorIdentifier( string s, BoundingRole addr_bounding_role = BoundingRole::NONE ) : 
        SpecificIdentifier(s, addr_bounding_role) {} ///< construct with initial name
    NODE_FUNCTIONS_FINAL    

	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production production, Policy policy ) override;
	Token GetSignifierToken() const override;
};


/// A proprocessor macro usage that may be used as a field, and takes 
/// arbitrary operands.
struct MacroConstructor : AdvanceDecl,
						  MembInitSeq
{
    NODE_FUNCTIONS_FINAL
    TreePtr<PreprocessorIdentifier> macro_name;
    TreePtr<AssetIdentifier> identifier;
    Sequence<Node> arguments; ///< Args taken in order, macro so can be anything
    TreePtr<Initialiser> initialiser;
    // TODO access, also see #877
    
    set<const TreePtrInterface *> GetDeclared() override;
	bool IsDeclaredAsXstructor(TreePtr<Node>) const override;
	Production GetMyProduction(const VN::RendererInterface *, Policy policy) const override;        
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy );
	Token GetSignifierToken() const override;
};


/// A proprocessor macro usage that may be used as a statement, and takes 
/// arbitrary operands.
struct MacroStatement : Statement 
{
    NODE_FUNCTIONS_FINAL
    TreePtr<PreprocessorIdentifier> identifier;
    Sequence<Node> arguments; ///< Args taken in order. Can be anything at all!
   	
   	Production GetMyProductionTerminal() const override;
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy );
	Token GetSignifierToken() const override;
	Token GetExplicitToken() const override;
};


/// Preprocessor decl-like stuff: includes, defines
struct PreProcDecl : virtual AdvanceDecl 
{
    NODE_FUNCTIONS
   	Production GetMyProductionTerminal() const override;   	

protected:
    string RenderPreProcDirective(string s, Policy policy) const;
};


/// Instruction to include a header file
struct Include : virtual PreProcDecl 
{
    NODE_FUNCTIONS
    TreePtr<String> filename;     
	
	shared_ptr<map<TreePtr<Identifier>, bool>> content;
	
	string GetRender( VN::RendererInterface *renderer, Production, Policy policy );
	virtual string CustomiseFilenameForInclude(TreePtr<String>, VN::RendererInterface *, Policy) { ASSERTFAIL() };
	Token GetSignifierToken() const override;
};


/// Instruction to include a system header file in <>
struct SystemInclude : Include 
{
    NODE_FUNCTIONS_FINAL
	string CustomiseFilenameForInclude(TreePtr<String> name, VN::RendererInterface *renderer, Policy policy) override;
};


/// Instruction to include a system header file in ""
struct LocalInclude : Include 
{
    NODE_FUNCTIONS_FINAL
	string CustomiseFilenameForInclude(TreePtr<String> name, VN::RendererInterface *renderer, Policy policy) override;
};

}; // end namespace  
   
#endif

